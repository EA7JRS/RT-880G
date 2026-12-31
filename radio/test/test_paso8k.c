/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El SINAD con el audio a 12 kHz de esta radio: tono de 1 kHz con ruido conocido, y el reloj desviado */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/paso8k.h"
#include "sinad.h"
static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)
static double gauss(void) { return sqrt(-2 * log((rand() + 1.) / (RAND_MAX + 2.))) * cos(2 * M_PI * rand() / RAND_MAX); }
static sinad_res_t mide(double amp, double ruido, double ppm_reloj, int ppm_dicho)
{
	paso8k_t p = { { 0, 0, 0 }, 0 };
	sinad_res_t r = { 0, 0, 0, 0 };
	int16_t x[97], y[97];
	double fs = 12000 * (1 + ppm_reloj / 1e6), blanco = 0;
	uint32_t k = 0;
	sinad_reset();
	for (int s = 0; s < 3; ) {
		for (int i = 0; i < 97; i++, k++) { const double g = gauss() * ruido; x[i] = (int16_t)lrint(amp * sin(2 * M_PI * 1000 * k / fs) + (g + blanco)); blanco = g; }       /* ruido sin nada a 6 kHz, como el de un filtro de voz */
		s += sinad_feed(y, paso_8k(&p, ppm_dicho, x, 97, y), &r);
	}
	return r;
}
int main(void)
{
	srand(880);
	V(mide(400, 0, 0, 0).sinad10 > 330);                       /* solo el tono: el techo de la medida, muy por encima de 12 y 20 dB */
	V(mide(400, 0, 450, 450).sinad10 > 330 && mide(400, 0, -900, -900).sinad10 > 330);
	V(mide(400, 0, 450, 0).sinad10 < 100);                    /* sin corregir el reloj no serviría */
	V(mide(0, 60, 0, 0).tone_pct < 20);                       /* sin tono, no hay SINAD */
	for (int db = 6; db <= 24; db += 6) {                     /* el mismo ruido y más tono: sube lo mismo */
		const double a = mide(400, 400 / pow(10, db / 20.) / 2, 420, 420).sinad10 / 10., b = mide(800, 400 / pow(10, db / 20.) / 2, 420, 420).sinad10 / 10.;
		const double na = pow(10, a / 10) - 1, nb = pow(10, b / 10) - 1;
		V(fabs(10 * log10(nb / na) - 6.02) < 0.6);
	}
	/* de cada 12 000, 8000, sin perder la cuenta entre trozos */
	{ paso8k_t p = { { 0, 0, 0 }, 0 }; int16_t x[50] = { 0 }, y[50]; int m = 0; for (int i = 0; i < 2400; i++) m += paso_8k(&p, 0, x, 50, y); V(m == 80000); }
	printf("SINAD a 12 kHz: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
