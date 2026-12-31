/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* De 12 000 a 8000 muestras por segundo, para la identificación de VOR (vorid.h): de cada tres, dos. Interpola en línea
 * recta; para un tono de 1020 Hz sobra. Guarda por dónde iba entre un trozo y el siguiente. */
#pragma once
#include <stdint.h>
typedef struct { int16_t antes; uint8_t k; } baja_t;
static inline int baja_8k(baja_t *b, const int16_t *x, int n, int16_t *y)      /* y: caben n */
{
	int m = 0;
	for (int i = 0; i < n; i++) {
		if (b->k == 0) y[m++] = x[i];
		else if (b->k == 2) y[m++] = (int16_t)((b->antes + x[i]) / 2);
		b->antes = x[i];
		b->k = (uint8_t)((b->k + 1) % 3);
	}
	return m;
}
