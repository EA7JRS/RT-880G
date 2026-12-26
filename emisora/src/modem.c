/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "modem.h"
#include <string.h>
#include "afsk.h"
#include "afsk12.h"
#include "fsk48.h"

modem_cuenta_t modem_cuenta;
modem_t modem_de(int ajuste, uint32_t hz)
{
	if (ajuste == MODEM_OFF) return MD_NADA;
	if (hz < 28000000u) return hz >= 2300000u ? MD_HF300 : MD_NADA;
	if (ajuste == MODEM_9600) return hz >= 400000000u ? MD_FSK9600 : MD_AFSK1200;  /* 9600 pide 25 kHz de canal: no cabe en 2 m ni en 10 m */
	return ajuste == MODEM_4800 ? MD_FSK4800 : MD_AFSK1200;
}
const char *modem_nombre(modem_t m)
{
	static const char *const n[] = { "MODEM OFF", "AFSK 1200", "FSK 4800", "300 bd USB", "FSK 9600" };
	return n[m <= MD_FSK9600 ? m : 0];
}
static int fsk(modem_t m) { return m == MD_FSK4800 || m == MD_FSK9600; }
int modem_emite(modem_t m) { return m == MD_AFSK1200 || fsk(m); }
uint32_t modem_ancho_hz(modem_t m) { return m == MD_FSK9600 ? 16000u : m == MD_FSK4800 ? 8000u : 0; }     /* dos veces la desviación más media velocidad */
uint32_t modem_tx_hz(modem_t m) { return m == MD_FSK9600 ? 48000u : m == MD_FSK4800 ? 24000u : 0; }
uint32_t modem_tx_desvio(modem_t m) { return m == MD_FSK9600 ? 3000u : m == MD_FSK4800 ? 1200u : 0; }

/* ---- emisión en FSK ----
 * Los símbolos los pone fsk48.c (HDLC, NRZI y el aleatorizador de G3RUH, como los trackers); aquí se les da forma. Cada
 * símbolo, +1 o -1, es un pulso gaussiano (BT 0,5) de tres periodos, a cinco muestras por periodo: la tabla suma
 * MODEM_TX_PICO en cada muestra, así que una ristra de símbolos iguales se queda justo en la desviación nominal. */
static const int16_t pulso[15] = { 6, 68, 485, 2110, 5783, 10595, 14206, 15414, 14206, 10595, 5783, 2110, 485, 68, 6 };
static struct { uint8_t trozo[36], fin, hay; uint8_t i, m; int8_t a[3]; uint8_t cola; } tx;       /* a: el símbolo que entra y los dos anteriores */

static int8_t simbolo(void)     /* el siguiente: +1, -1, o 0 cuando ya no quedan */
{
	if (tx.i >= 144) {
		if (tx.fin || !tx.hay) { tx.hay = 0; return 0; }
		const int r = fsk48_chunk(tx.trozo);
		if (!r) { tx.hay = 0; return 0; }
		tx.fin = r == 2; tx.i = 0;
	}
	const int d = tx.trozo[tx.i >> 2] >> (6 - 2 * (tx.i & 3)) & 3;
	tx.i++;
	return d == 1 ? 1 : d == 3 ? -1 : 0;
}
int modem_tx_pon(modem_t m, const uint8_t *f, int len, int fec)
{
	memset(&tx, 0, sizeof tx);
	if (!fsk(m) || len <= 0 || len > AX25_MAX) return 0;
	/* 100 ms de banderas antes de la trama, para que el receptor abra y enganche el reloj (fsk48 cuenta a 4800) */
	if (!fsk48_tx_build(f, len, fec >= 0 && fec < FEC_N ? fec : FEC_AX25, m == MD_FSK9600 ? 200 : 100)) return 0;
	tx.hay = 1; tx.i = 144; tx.cola = 3;
	return 1;
}
int modem_tx_muestras(int16_t *x, int max)
{
	int n = 0;
	while (n < max) {
		if (!tx.m) {            /* empieza un periodo: entra un símbolo; al acabarse, tres periodos más para vaciar el filtro */
			if (!tx.hay && !tx.cola) break;
			tx.a[2] = tx.a[1]; tx.a[1] = tx.a[0]; tx.a[0] = simbolo();
			if (!tx.hay) tx.cola--;
		}
		x[n++] = (int16_t)(tx.a[0] * pulso[tx.m] + tx.a[1] * pulso[tx.m + 5] + tx.a[2] * pulso[tx.m + 10]);
		tx.m = (uint8_t)((tx.m + 1) % 5);
	}
	return n;
}

/* Las tramas esperan aquí a que las recoja el bucle principal: el audio llega desde una interrupción */
#define COLA 2
static struct { uint8_t f[AX25_MAX]; uint16_t n; } cola[COLA];
static volatile uint8_t pon, saca;
static uint8_t puesto;          /* el decodificador que está en marcha (dec_t) */

static void guarda(const uint8_t *f, int len, int corregida)
{
	modem_cuenta.tramas++;
	if (corregida) modem_cuenta.corregidas++;
	if (len <= 0 || len > AX25_MAX) return;
	if ((uint8_t)(pon - saca) >= COLA) { modem_cuenta.perdidas++; return; }
	memcpy(cola[pon % COLA].f, f, (size_t)len); cola[pon % COLA].n = (uint16_t)len;
	pon++;
}
static void de_afsk(const uint8_t *f, int len, int kind, int fixed) { (void)kind; guarda(f, len, fixed); }
static void de_afsk12(const uint8_t *f, int len, int corregida) { guarda(f, len, corregida); }
static void de_fsk(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)kind; (void)ctx; guarda(f, len, fixed); }

void modem_reinicia(void) { puesto = DEC_NADA; pon = saca = 0; memset(&modem_cuenta, 0, sizeof modem_cuenta); }
void modem_audio(dec_t dec, const int16_t *x, int n)
{
	if (dec != DEC_APRS300 && dec != DEC_APRS48 && dec != DEC_APRS96 && dec != DEC_APRS12) { puesto = DEC_NADA; return; }
	if (dec != puesto) {            /* al cambiar, desde cero: todos comparten la memoria de FX.25 e IL2P */
		puesto = (uint8_t)dec;
		afsk_init(de_afsk);
		if (dec == DEC_APRS12) afsk12_inicio(de_afsk12);
		else if (dec != DEC_APRS300) fsk48_rx_start(afsk_fec(), de_fsk, 0);    /* 4800 y 9600: el mismo, a cinco muestras por bit */
	}
	if (dec == DEC_APRS12) { afsk12_muestras(x, n); afsk12_trabaja(n * 33); }
	else if (dec == DEC_APRS300) afsk_samples300(x, n);
	else fsk48_samples(x, n);
}
int modem_saca(uint8_t *f, int max)
{
	if (saca == pon) return 0;
	const int n = cola[saca % COLA].n;
	if (n <= max) memcpy(f, cola[saca % COLA].f, (size_t)n);
	saca++;
	return n <= max ? n : 0;
}
int modem_ocupado(void) { return puesto == DEC_APRS12 ? afsk12_ocupado() : puesto == DEC_APRS300 ? afsk_busy() : puesto == DEC_APRS48 || puesto == DEC_APRS96 ? fsk48_busy() : 0; }
