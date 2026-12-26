/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "modem.h"
#include <string.h>
#include "afsk300.h"
#include "afsk12.h"
#include "ax25.h"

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
 * La línea es la de los trackers APRS LoRa+ y la de fsk48.c de WAVE-X+, bit a bit: HDLC y NRZI (que empieza en 0, al
 * revés que el de AFSK), y el aleatorizador de G3RUH (x^17 + x^12 + 1); IL2P va tal cual, sin NRZI ni aleatorizador.
 * Detrás, 32 bits más repitiendo el último, para que el receptor vea el final. La línea se guarda en bits (512 bytes).
 * Cada símbolo, +1 o -1, es un pulso gaussiano (BT 0,5) de tres periodos, a cinco muestras por periodo: la tabla suma
 * MODEM_TX_PICO en cada muestra, así que una ristra de símbolos iguales se queda justo en la desviación nominal. */
static const int16_t pulso[15] = { 6, 68, 485, 2110, 5783, 10595, 14206, 15414, 14206, 10595, 5783, 2110, 485, 68, 6 };
#define LINEA 4096              /* bits: una trama de 330 bytes con sus banderas, o FX.25 con 64 bytes de control */
static struct { uint8_t bits[LINEA / 8]; uint16_t n, i; uint32_t lfsr; uint8_t hay, m, cola, il2p, ultimo, llena; int8_t a[3]; } tx;   /* a: el símbolo que entra y los dos anteriores */

static void linea(int b)        /* un bit de línea (ya con NRZI), aleatorizado, a la cola */
{
	tx.ultimo = (uint8_t)b;
	if (!tx.il2p) { b = (b ^ (int)(tx.lfsr >> 16) ^ (int)(tx.lfsr >> 11)) & 1; tx.lfsr = (tx.lfsr << 1 | (uint32_t)b) & 0x1FFFF; }
	if (tx.n >= LINEA) { tx.llena = 1; return; }
	if (b) tx.bits[tx.n >> 3] |= (uint8_t)(0x80 >> (tx.n & 7));
	tx.n++;
}
static void de_ax25_tx(int tono, void *ctx) { (void)ctx; linea(tx.il2p ? tono : !tono); }
int modem_tx_bits(const uint8_t **bits) { *bits = tx.bits; return tx.n; }
static int8_t simbolo(void)     /* el siguiente: +1, -1, o 0 cuando ya no quedan */
{
	if (!tx.hay || tx.i >= tx.n) { tx.hay = 0; return 0; }
	const int b = tx.bits[tx.i >> 3] >> (7 - (tx.i & 7)) & 1;
	tx.i++;
	return b ? 1 : -1;
}
int modem_tx_pon(modem_t m, const uint8_t *f, int len, int fec)
{
	memset(&tx, 0, sizeof tx);
	if (!fsk(m) || len <= 0 || len > AX25_MAX) return 0;
	const int tipo = ax25_tx_kind(f, len, fec >= 0 && fec < FEC_N ? fec : FEC_AX25);
	/* 100 ms de banderas (o de 0x55 en IL2P) antes de la trama, para que el receptor abra y enganche el reloj; si no cabe, menos */
	for (int antes = m == MD_FSK9600 ? 120 : 60; ; antes = antes > 8 ? antes - 8 : 0) {
		memset(&tx, 0, sizeof tx); tx.il2p = tipo == FEC_IL2P;
		ax25_tx_stream(f, len, tipo, antes, de_ax25_tx, 0);
		const int fin = tx.ultimo;
		for (int i = 0; i < 32; i++) linea(fin);
		if (!tx.llena) break;
		if (!antes) { memset(&tx, 0, sizeof tx); return 0; }
	}
	tx.hay = 1; tx.cola = 3;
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
static void de_modem(const uint8_t *f, int len, int corregida) { guarda(f, len, corregida); }

void modem_reinicia(void) { puesto = DEC_NADA; pon = saca = 0; memset(&modem_cuenta, 0, sizeof modem_cuenta); }
void modem_audio(dec_t dec, const int16_t *x, int n)
{
	if (dec != DEC_APRS300 && dec != DEC_APRS48 && dec != DEC_APRS96 && dec != DEC_APRS12) { puesto = DEC_NADA; return; }
	if (dec != puesto) {            /* al cambiar, desde cero */
		puesto = (uint8_t)dec;
		if (dec == DEC_APRS12) afsk12_inicio(de_modem);
		else if (dec == DEC_APRS300) afsk300_inicio(de_modem);
		else g3ruh_inicio(de_modem);            /* 4800 y 9600: el mismo, a cinco muestras por bit */
	}
	if (dec == DEC_APRS12) { afsk12_muestras(x, n); afsk12_trabaja(n * 33); }
	else if (dec == DEC_APRS300) afsk300_muestras(x, n);
	else { g3ruh_muestras(x, n); afsk12_trabaja(dec == DEC_APRS96 ? n * 3 : n * 6); }
}
int modem_saca(uint8_t *f, int max)
{
	if (saca == pon) return 0;
	const int n = cola[saca % COLA].n;
	if (n <= max) memcpy(f, cola[saca % COLA].f, (size_t)n);
	saca++;
	return n <= max ? n : 0;
}
int modem_ocupado(void) { return puesto == DEC_APRS300 ? afsk300_ocupado() : puesto != DEC_NADA ? afsk12_ocupado() : 0; }
