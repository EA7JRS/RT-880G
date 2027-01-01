/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* MDC-1200: las tramas de grabaciones reales, byte a byte; ida y vuelta por el audio con ruido, desfase y poco nivel;
 * y que el ruido, la voz de pega y los tonos sueltos no den ninguna */
#include "../src/mdc.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int hechas, fallos;
#define V(c) do { hechas++; if (!(c)) { fallos++; printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
static double ruido(double s) { double a = 0; for (int i = 0; i < 12; i++) a += rand() / (double)RAND_MAX; return (a - 6) * s; }
static double fase;
static int antes;
/* un bit al aire: sumado con el anterior, y el tono, con la fase seguida. hz: el reloj del que emite */
static int pon_bit(int16_t *x, int n, int v, double nivel, double s, double hz, double *resto)
{
	const int t = v ^ antes; antes = v;
	for (*resto += hz / 1200.0; *resto >= 1.0; *resto -= 1.0) { fase += 2 * M_PI * (t ? 1800 : 1200) / hz; x[n++] = (int16_t)(nivel * sin(fase) + ruido(s)); }
	return n;
}
static int modula(int16_t *x, const uint8_t b[14], int pre, double nivel, double s, double hz)
{
	static const uint8_t sinc[5] = { 0x07, 0x09, 0x2A, 0x44, 0x6F };
	int n = 0; double resto = 0; uint8_t m[112];
	for (int k = 0; k < 112; k++) m[k] = 0;
	for (int k = 0; k < 112; k++) { const int d = (k % 16) * 7 + k / 16; m[k] = (uint8_t)(b[d >> 3] >> (d & 7) & 1); }
	for (int i = 0; i < pre; i++) n = pon_bit(x, n, 0, nivel, s, hz, &resto);
	for (int i = 0; i < 40; i++) n = pon_bit(x, n, sinc[i >> 3] >> (7 - (i & 7)) & 1, nivel, s, hz, &resto);
	for (int k = 0; k < 112; k++) n = pon_bit(x, n, m[k], nivel, s, hz, &resto);
	for (int i = 0; i < 8; i++) n = pon_bit(x, n, 0, nivel, s, hz, &resto);
	return n;
}
static int pasa(mdc_rx_t *r, const int16_t *x, int n, mdc_t *o) { int c = 0; for (int i = 0; i < n; i++) if (mdc_muestra(r, x[i], o)) c++; return c; }
int main(void)
{
	static int16_t x[12000]; uint8_t b[14]; mdc_rx_t r; mdc_t o, t = { 0x01, 0x80, 0, 0x6513 };
	/* las de las grabaciones reales (tools/mdc1200.py) */
	static const uint8_t real1[14] = { 0x01, 0x80, 0x65, 0x13, 0x5F, 0xD6, 0x00, 0x65, 0x80, 0x23, 0xEB, 0x05, 0xD3, 0x2C };
	static const uint8_t real2[14] = { 0x01, 0x00, 0x65, 0x22, 0xB9, 0xFA, 0x00, 0x65, 0x00, 0x11, 0x7E, 0x31, 0xE9, 0x22 };
	mdc_arma(&t, b); V(!memcmp(b, real1, 14));
	t.arg = 0; t.unidad = 0x6522; mdc_arma(&t, b); V(!memcmp(b, real2, 14));
	srand(1200);
	/* limpia, con ruido, floja, con el reloj del emisor desviado, y empezando en cualquier muestra */
	static const struct { double nivel, s, hz; } caso[] = { { 8000, 0, 12000 }, { 8000, 2500, 12000 }, { 300, 60, 12000 }, { 20000, 4000, 12000 }, { 8000, 1500, 12030 }, { 8000, 1500, 11970 } };
	for (unsigned c = 0; c < sizeof caso / sizeof caso[0]; c++)
		for (int v = 0; v < 40; v++) {
			mdc_t q = { (uint8_t)rand(), (uint8_t)rand(), (uint8_t)rand(), (uint16_t)rand() };
			mdc_arma(&q, b); mdc_inicio(&r); fase = rand(); antes = v & 1;       /* antes = 1: la sincronía llega negada */
			int n = 0; for (int i = 0; i < 37 + v; i++) x[n++] = (int16_t)ruido(caso[c].s);
			n += modula(x + n, b, 24 + v % 9, caso[c].nivel, caso[c].s, caso[c].hz);
			for (int i = 0; i < 400; i++) x[n++] = (int16_t)ruido(caso[c].s);
			memset(&o, 0, sizeof o);
			{ const int cu = pasa(&r, x, n, &o); if (cu != 1) printf("caso %u v %d: %d\n", c, v, cu); V(cu == 1); } V(o.orden == q.orden && o.arg == q.arg && o.unidad == q.unidad && o.estado == q.estado);
		}
	/* dos seguidas iguales (al pulsar y repetida): dos; y un bit cambiado en los datos: ninguna */
	mdc_arma(&t, b); mdc_inicio(&r); fase = 0; antes = 0;
	int n = modula(x, b, 24, 8000, 500, 12000); n += modula(x + n, b, 200, 8000, 500, 12000);
	V(pasa(&r, x, n, &o) == 2);
	b[2] ^= 0x10; mdc_inicio(&r); n = modula(x, b, 24, 8000, 0, 12000); V(pasa(&r, x, n, &o) == 0);
	/* diez minutos de ruido, de tonos y de «voz»: nada */
	mdc_inicio(&r); int falsas = 0;
	for (long i = 0; i < 12000L * 600; i++) {
		const double tt = (double)i / 12000;
		const int16_t v = i < 12000L * 200 ? (int16_t)ruido(6000) : i < 12000L * 400 ? (int16_t)(9000 * sin(2 * M_PI * (i / 24000 % 2 ? 1200 : 1800) * tt))
			: (int16_t)(5000 * sin(2 * M_PI * (300 + 900 * sin(2 * M_PI * 3 * tt)) * tt) + 3000 * sin(2 * M_PI * 1750 * tt) + ruido(1500));
		if (mdc_muestra(&r, v, &o)) falsas++;
	}
	V(falsas == 0);
	printf("mdc: %d comprobaciones, %d fallos\n", hechas, fallos);
	return fallos != 0;
}
