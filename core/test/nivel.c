/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El nivelador: el mismo pico a la salida con audio fuerte o flojo, sin recortar y sin deformar. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/nivel.h"

static int n, f;
#define V(c) do { n++; if (!(c)) { f++; printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static int16_t x[16000];
static int pico(int de, int a) { int m = 0; for (int i = de; i < a; i++) if (abs(x[i]) > m) m = abs(x[i]); return m; }
static void tono(int amp, int de, int a) { for (int i = de; i < a; i++) x[i] = (int16_t)lrint(amp * sin(2 * M_PI * 1200 * i / 8000)); }
int main(void)
{
	nivel_t q;
	/* de 30000 a 320 de pico (40 dB): a la salida, lo mismo */
	for (int amp = 30000; amp >= 320; amp = amp * 2 / 3) {
		nivel_inicio(&q); tono(amp, 0, 8000);
		for (int i = 0; i < 8000; i += 80) nivel(&q, x + i, 80);       /* a trozos, como llega */
		V(pico(4000, 8000) > NIVEL_PICO * 97 / 100 && pico(0, 8000) <= NIVEL_PICO);
	}
	/* más flojo que eso: no pasa de 64 veces */
	nivel_inicio(&q); tono(100, 0, 8000); nivel(&q, x, 8000);
	V(pico(4000, 8000) <= 100 * NIVEL_MAX * 101 / 100 && pico(4000, 8000) > 100 * NIVEL_MAX * 9 / 10);
	/* silencio: silencio */
	nivel_inicio(&q); tono(0, 0, 8000); nivel(&q, x, 8000); V(pico(0, 8000) == 0);
	/* tras un rato flojo llega uno fuerte: ni una muestra recortada */
	nivel_inicio(&q); tono(400, 0, 8000); tono(30000, 8000, 16000); nivel(&q, x, 16000);
	V(pico(8000, 16000) <= NIVEL_PICO && pico(8000, 16000) > NIVEL_PICO * 97 / 100);
	/* y tras uno fuerte, uno flojo: en un segundo y medio ha vuelto a subir */
	nivel_inicio(&q); tono(30000, 0, 2000); tono(1000, 2000, 16000); nivel(&q, x, 16000);
	V(pico(2000, 2400) < NIVEL_PICO / 10); V(pico(14000, 16000) > NIVEL_PICO * 9 / 10);
	/* no deforma: un tono sale tono (el tercer armónico, 50 dB por debajo) */
	nivel_inicio(&q); tono(3000, 0, 8000); nivel(&q, x, 8000);
	double a1 = 0, b1 = 0, a3 = 0, b3 = 0;
	for (int i = 4000; i < 8000; i++) { const double w = 2 * M_PI * 1200 * i / 8000; a1 += x[i] * sin(w); b1 += x[i] * cos(w); a3 += x[i] * sin(3 * w); b3 += x[i] * cos(3 * w); }
	V(sqrt(a3 * a3 + b3 * b3) < sqrt(a1 * a1 + b1 * b1) / 316);
	/* los extremos de 16 bits */
	nivel_inicio(&q); for (int i = 0; i < 8000; i++) x[i] = i & 1 ? 32767 : -32768; nivel(&q, x, 8000); V(pico(0, 8000) <= NIVEL_PICO);
	printf("nivelador: %d comprobaciones, %d fallos\n", n, f);
	return f != 0;
}
