/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Un bloque de ACARS hecho en el PC, para las pruebas: nada de esto va en la radio */
#pragma once
#include <math.h>
#include <stdint.h>
#include "acars.h"
static unsigned rnd = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rnd = rnd * 1103515245u + 12345u; s += (rnd >> 8 & 0xFFFF) / 65536.0; } return s - 6; }
static uint8_t par(int c) { int u = 0; for (int i = 0; i < 7; i++) u += c >> i & 1; return (uint8_t)(c | (u & 1 ? 0 : 0x80)); }
static uint16_t crc1(uint16_t c, uint8_t v) { c ^= v; for (int i = 0; i < 8; i++) c = (uint16_t)(c & 1 ? c >> 1 ^ 0x8408 : c >> 1); return c; }
static int bloque(const char *cab, const char *texto, int fin, uint8_t *o)      /* de tras SOH al CRC */
{
	int k = 0; uint16_t c = 0;
	for (const char *p = cab; *p; p++) o[k++] = par(*p);
	if (texto) { o[k++] = par(2); for (const char *p = texto; *p; p++) o[k++] = par(*p); }
	o[k++] = par(fin);
	for (int i = 0; i < k; i++) c = crc1(c, o[i]);
	o[k++] = (uint8_t)c; o[k++] = (uint8_t)(c >> 8);
	return k;
}
static int16_t pcm[400000];
static int modula(const uint8_t *b, int k, double sigma, double ppm, int signo)       /* ppm: el reloj de la radio frente al del avión, tonos y bits a la vez */
{
	static uint8_t bits[4000]; int nb = 0, ns = 0, antes = 1;
	for (int i = 0; i < 128; i++) bits[nb++] = 1;
	static const uint8_t pre[] = { 0x2B, 0x2A, 0x16, 0x16, 0x01 };
	for (int i = 0; i < 5 + k + 1; i++) { const int v = i < 2 ? pre[i] | 0x80 : i < 5 ? pre[i] : i < 5 + k ? b[i - 5] : 0x7F; for (int t = 0; t < 8; t++) bits[nb++] = (uint8_t)(v >> t & 1); }
	const double spb = ACARS_FS / (2400.0 * (1 + ppm * 1e-6)); double f = 0;
	for (int i = 0; i < 2000; i++) pcm[ns++] = (int16_t)(4000 * sigma * gauss());
	int ult = -1, tono = 2400;
	for (int s = 0; s < (int)(nb * spb); s++) {
		const int i = (int)(s / spb);
		if (i != ult) { tono = bits[i] == antes ? 2400 : 1200; antes = bits[i]; ult = i; }      /* 1200: el bit cambia */
		f += 2 * M_PI * tono * (1 + ppm * 1e-6) / ACARS_FS;
		const double v = 4000 * (signo * sin(f) + sigma * gauss()); pcm[ns++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
	}
	for (int i = 0; i < 2000; i++) pcm[ns++] = (int16_t)(4000 * sigma * gauss());
	return ns;
}
