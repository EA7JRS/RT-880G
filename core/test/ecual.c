/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El ecualizador: lo que sube y baja cada mando, en dB, con tonos a 8 kHz. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../src/ecual.h"

static int n, f;
#define V(c) do { n++; if (!(c)) { f++; printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static double db(int graves, int agudos, double hz, int amp)
{
	static int16_t x[8000];
	ecual_t e;
	double a = 0, b = 0;
	ecual_pon(&e, graves, agudos);
	for (int i = 0; i < 8000; i++) x[i] = (int16_t)lrint(amp * sin(2 * M_PI * hz * i / 8000));
	for (int i = 0; i < 8000; i += 80) ecual(&e, x + i, 80);                /* a trozos, como llega */
	for (int i = 4000; i < 8000; i++) { a += x[i] * sin(2 * M_PI * hz * i / 8000); b += x[i] * cos(2 * M_PI * hz * i / 8000); }
	return 20 * log10(sqrt(a * a + b * b) / 2000 / amp);
}
int main(void)
{
	static int16_t x[4000], y[4000];
	ecual_t e;
	unsigned r = 1;
	/* en plano no cambia ni una muestra */
	for (int i = 0; i < 4000; i++) { r = r * 1103515245u + 12345u; x[i] = y[i] = (int16_t)(r >> 16); }
	ecual_pon(&e, 0, 0); ecual(&e, x, 4000); V(!memcmp(x, y, sizeof x));
	ecual_pon(&e, 1, -1); ecual(&e, x, 4000); V(!memcmp(x, y, sizeof x));  /* menos de un paso: plano */
	/* graves: suben abajo y casi no tocan arriba */
	V(db(12, 0, 100, 3000) > 10.5 && db(12, 0, 100, 3000) < 12.3);
	V(db(12, 0, 2500, 3000) < 1.0 && db(12, 0, 2500, 3000) > -0.2);
	V(db(-12, 0, 100, 3000) < -8.5 && db(-12, 0, 100, 3000) > -12.3);
	V(fabs(db(-12, 0, 2500, 3000)) < 1.0);
	/* agudos: suben arriba y casi no tocan abajo */
	V(db(0, 12, 3500, 3000) > 9.0 && db(0, 12, 3500, 3000) < 12.3);
	V(fabs(db(0, 12, 200, 3000)) < 1.0);
	V(db(0, -12, 3500, 3000) < -6.5 && db(0, -12, 3500, 3000) > -12.3);
	/* cada paso sube más que el anterior, y los dos mandos no se pisan */
	for (int g = -9; g <= 12; g += 3) V(db(g, 0, 100, 3000) > db(g - 3, 0, 100, 3000) + 1.5);
	for (int g = -9; g <= 12; g += 3) V(db(0, g, 3500, 3000) > db(0, g - 3, 3500, 3000) + 1.2);
	V(fabs(db(6, 6, 100, 3000) - db(6, 0, 100, 3000)) < 0.6 && fabs(db(6, 6, 3500, 3000) - db(0, 6, 3500, 3000)) < 0.8);
	V(fabs(db(12, 0, 100, 30) - db(12, 0, 100, 3000)) < 0.5);              /* lo flojo, igual que lo fuerte */
	/* bajar deshace lo que hace subir */
	for (int i = 0; i < 4000; i++) { r = r * 1103515245u + 12345u; x[i] = y[i] = (int16_t)((int)(r >> 18) - 8192); }
	{ ecual_t d; int peor = 0; ecual_pon(&e, 9, 6); ecual_pon(&d, -9, -6); ecual(&e, x, 4000); ecual(&d, x, 4000);
	  for (int i = 0; i < 4000; i++) { const int q = x[i] > y[i] ? x[i] - y[i] : y[i] - x[i]; if (q > peor) peor = q; } V(peor <= 3); }
	/* a tope se recorta: no da la vuelta */
	for (int i = 0; i < 4000; i++) x[i] = (int16_t)(i / 20 % 2 ? 32767 : -32768);
	ecual_pon(&e, 12, 12); ecual(&e, x, 4000);
	{ int mal = 0; for (int i = 4; i < 4000; i++) if ((i / 20 % 2 ? 1 : -1) * x[i] < 20000 && i % 20 > 3) mal++; V(!mal); }
	printf("ecualizador: %d comprobaciones, %d fallos\n", n, f);
	return f != 0;
}
