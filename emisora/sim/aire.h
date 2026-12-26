/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El audio que daría el receptor con una trama APRS en el aire, para las pruebas y el simulador. Sin biblioteca de C. */
#pragma once
#include <stdint.h>
#include "ax25.h"
#include "fsk48.h"

/* A 300 bd en onda corta: tonos de 1600 y 1800 Hz, a 8000 muestras por segundo. Devuelve las muestras; 0 si no caben */
__attribute__((unused)) static int aire_300(const uint8_t *f, int len, int16_t *out, int max)
{
	static const int16_t seno[64] = { 0, 1606, 3196, 4756, 6270, 7723, 9102, 10393, 11585, 12664, 13622, 14449, 15136, 15678, 16068, 16304, 16383, 16304, 16068, 15678, 15136, 14449, 13622,
		12664, 11585, 10393, 9102, 7723, 6270, 4756, 3196, 1606, 0, -1606, -3196, -4756, -6270, -7723, -9102, -10393, -11585, -12664, -13622, -14449, -15136, -15678, -16068, -16304, -16383,
		-16304, -16068, -15678, -15136, -14449, -13622, -12664, -11585, -10393, -9102, -7723, -6270, -4756, -3196, -1606 };
	static uint8_t bits[520];
	const int nb = ax25_tx_bits(f, len, FEC_AX25, 12, bits, (int)sizeof bits);
	int n = 0;
	uint32_t fase = 0, t = 0;               /* t: bits, en 1/8000 de 300 */
	if (!nb || nb * 27 + 1600 > max) return 0;
	for (int i = 0; i < 800; i++) out[n++] = 0;
	for (int i = 0; i < nb; i++) {
		const uint32_t paso = (bits[i >> 3] >> (7 - (i & 7)) & 1) ? 858993459u : 966367642u;    /* 1600 y 1800 Hz */
		for (t += 8000; t >= 300; t -= 300) { fase += paso; out[n++] = (int16_t)(seno[fase >> 26] / 2); }
	}
	for (int i = 0; i < 800; i++) out[n++] = 0;
	return n;
}
/* AFSK 1200 en VHF: lo que sale del discriminador, a 12 000 muestras por segundo: tonos de 1200 y 2200 Hz, el de 2200 a
 * `espacio` / 16 del otro (16: plano; 8: con desénfasis), y ruido blanco de desviación `ruido`, que es lo que cuesta leer */
__attribute__((unused)) static int aire_1200(const uint8_t *f, int len, int fec, int espacio, int ruido, uint32_t semilla, int16_t *out, int max)
{
	static const int16_t seno[16] = { 0, 1531, 2828, 3696, 4000, 3696, 2828, 1531, 0, -1531, -2828, -3696, -4000, -3696, -2828, -1531 };
	static uint8_t bits[700];
	const int nb = ax25_tx_bits(f, len, fec, 30, bits, (int)sizeof bits);
	int n = 0;
	uint32_t fase = 0;
	if (!nb || nb * 10 + 2400 > max) return 0;
	for (int i = -1200; i < nb * 10 + 1200; i++) {
		int32_t v = 0, r = 0;
		if (i >= 0 && i < nb * 10) {
			const int tono = bits[i / 10 >> 3] >> (7 - (i / 10 & 7)) & 1;
			fase += tono ? 429496730u : 787410671u;         /* 1200 y 2200 Hz */
			const int32_t a = seno[fase >> 28], b = seno[((fase >> 28) + 1) & 15];
			v = a + (((b - a) * (int32_t)(fase >> 20 & 255)) >> 8);
			if (!tono) v = v * espacio / 16;
		}
		for (int k = 0; k < 4; k++) { semilla = semilla * 1664525u + 1013904223u; r += (int32_t)(semilla >> 16) - 32768; }       /* desviación 37 837 */
		out[n++] = (int16_t)(v + r / 64 * ruido / 591);
	}
	return n;
}
/* FSK 4800: lo que sale del discriminador, a 24 000 muestras por segundo (cinco por bit), con los flancos redondeados */
__attribute__((unused)) static int aire_4800(const uint8_t *f, int len, int fec, int16_t *out, int max)
{
	uint8_t c[36];
	int n = 0, r, antes = 0;
	if (!fsk48_tx_build(f, len, fec, 40)) return 0;
	for (int i = 0; i < 480 && n < max; i++) out[n++] = 0;
	while ((r = fsk48_chunk(c)) != 0) {
		for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) {
			const int d = c[i] >> (6 - 2 * j) & 3, s = d == 1 ? 6000 : d == 3 ? -6000 : 0;
			if (n + 5 > max) return 0;
			out[n++] = (int16_t)((antes + s) / 2); for (int k = 1; k < 5; k++) out[n++] = (int16_t)s;
			antes = s;
		}
		if (r == 2) break;
	}
	for (int i = 0; i < 480 && n < max; i++) out[n++] = 0;
	return n;
}
