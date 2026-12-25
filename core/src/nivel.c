/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "nivel.h"

#define SUELO (NIVEL_PICO / NIVEL_MAX)
void nivel_inicio(nivel_t *n) { n->pico = SUELO; }
void nivel(nivel_t *n, int16_t *x, int len)
{
	int32_t p = n->pico;
	for (int i = 0; i < len; i++) {
		const int32_t v = x[i], a = v < 0 ? -v : v;
		if (a > p) p = a; else p -= (p >> 10) + 1;      /* a 8 kHz, un octavo de segundo */
		if (p < SUELO) p = SUELO;
		x[i] = (int16_t)(v * (NIVEL_PICO * 256 / p) / 256);     /* |v| <= p: no pasa de NIVEL_PICO */
	}
	n->pico = p;
}
