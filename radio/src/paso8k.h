/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* De 12 000 a 8000 muestras por segundo corrigiendo el error del reloj, para el medidor de SINAD (sinad.h). «ppm»: lo que
 * el reloj va rápido, medido con el GPS (afina.h). Interpola con cuatro muestras: con dos, la propia interpolación mete
 * distorsión a −30 dB de un tono de 1 kHz. */
#pragma once
#include <stdint.h>
typedef struct { int16_t h[3]; uint32_t fase; } paso8k_t;       /* fase: lo que falta para la muestra siguiente, Q20 */
static inline int paso_8k(paso8k_t *p, int32_t ppm, const int16_t *x, int n, int16_t *y)        /* y: caben n */
{
	const uint32_t uno = 1u << 20;
	if (ppm > 20000) ppm = 20000;
	if (ppm < -20000) ppm = -20000;
	const uint32_t paso = (uint32_t)((int64_t)(uno + uno / 2) * (1000000 + ppm) / 1000000);
	int m = 0;
	for (int i = 0; i < n; i++) {
		const int32_t a = p->h[0], b = p->h[1], c = p->h[2], d = x[i];
		if (p->fase < uno) {            /* cae entre b y c */
			const int64_t f = p->fase >> 5;         /* Q15 */
			int64_t s = -a + 3 * b - 3 * c + d;
			s = (s * f >> 15) + (2 * a - 5 * b + 4 * c - d);
			s = (s * f >> 15) + (c - a);
			s = ((s * f >> 15) + 2 * b) / 2;
			y[m++] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
			p->fase += paso;
		}
		p->fase -= uno;
		p->h[0] = p->h[1]; p->h[1] = p->h[2]; p->h[2] = x[i];
	}
	return m;
}
