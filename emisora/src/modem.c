/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "modem.h"
#include <string.h>
#include "afsk.h"
#include "fsk48.h"

modem_cuenta_t modem_cuenta;
modem_t modem_de(int ajuste, uint32_t hz)
{
	if (ajuste == MODEM_OFF) return MD_NADA;
	if (hz < 28000000u) return hz >= 2300000u ? MD_HF300 : MD_NADA;
	return ajuste == MODEM_4800 ? MD_FSK4800 : MD_AFSK1200;
}
const char *modem_nombre(modem_t m)
{
	static const char *const n[] = { "MODEM OFF", "AFSK 1200", "FSK 4800", "300 bd USB" };
	return n[m <= MD_HF300 ? m : 0];
}
int modem_emite(modem_t m) { return m == MD_AFSK1200; }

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
static void de_fsk(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)kind; (void)ctx; guarda(f, len, fixed); }

void modem_reinicia(void) { puesto = DEC_NADA; pon = saca = 0; memset(&modem_cuenta, 0, sizeof modem_cuenta); }
void modem_audio(dec_t dec, const int16_t *x, int n)
{
	if (dec != DEC_APRS300 && dec != DEC_APRS48) { puesto = DEC_NADA; return; }
	if (dec != puesto) {            /* al cambiar, desde cero: los dos comparten la memoria de FX.25 e IL2P */
		puesto = (uint8_t)dec;
		afsk_init(de_afsk);
		if (dec == DEC_APRS48) fsk48_rx_start(afsk_fec(), de_fsk, 0);
	}
	if (dec == DEC_APRS300) afsk_samples300(x, n); else fsk48_samples(x, n);
}
int modem_saca(uint8_t *f, int max)
{
	if (saca == pon) return 0;
	const int n = cola[saca % COLA].n;
	if (n <= max) memcpy(f, cola[saca % COLA].f, (size_t)n);
	saca++;
	return n <= max ? n : 0;
}
int modem_ocupado(void) { return puesto == DEC_APRS300 ? afsk_busy() : puesto == DEC_APRS48 ? fsk48_busy() : 0; }
