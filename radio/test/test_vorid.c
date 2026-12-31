/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La identificación de VOR como llega en la radio: Morse de 1020 Hz a 12 000 muestras por segundo, bajada a 8000
 * (baja.h) y leída por vorid.c. Con el nivel de PA5 (pocos cientos de cuentas) y con ruido */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/baja.h"
#include "vorid.h"
static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO línea %d: %s (%s, %d)\n", __LINE__, #c, vorid.id, vorid.estado); } } while (0)
static void emite(const char *clave, double amp, double ruido, int seg)      /* clave: en puntos de 160 ms, repetida cada 8 s */
{
	static int16_t x[128], y[128];
	baja_t b = { 0, 0 };
	vorid_inicio();
	int k = 0, trozo = 1; const int l = (int)strlen(clave);
	for (long i = 0; i < 12000L * seg; i++) {
		const int p = (int)((double)(i % 96000) / 12000 / 0.16);
		const double t = p < l && clave[p] == '1' ? amp * sin(2 * M_PI * 1020 * (double)i / 12000) : 0;
		x[k++] = (int16_t)(t + ruido * ((rand() % 2001 - 1000) / 577.0));
		if (k == trozo) { vorid_muestras(y, baja_8k(&b, x, k, y)); k = 0; trozo = trozo % 127 + 1; }      /* en trozos desiguales, como el anillo */
	}
}
int main(void)
{
	const char *jrz = "1011101110111000101110100011101110101";      /* J R Z */
	{ int16_t x[9], y[9]; baja_t b = { 0, 0 }; for (int i = 0; i < 9; i++) x[i] = (int16_t)(100 * i); V(baja_8k(&b, x, 4, y) == 3 && baja_8k(&b, x, 5, y + 3) == 3); V(y[0] == 0 && y[1] == 150 && y[2] == 300); }
	srand(880);
	emite(jrz, 3000, 0, 40); V(!strcmp(vorid.id, "JRZ") && vorid.estado == VID_SEGURO);
	emite(jrz, 300, 100, 60); V(!strcmp(vorid.id, "JRZ") && vorid.estado == VID_SEGURO);
	emite(jrz, 300, 300, 90); V(!strcmp(vorid.id, "JRZ") && vorid.estado == VID_SEGURO);
	emite("", 0, 300, 90); V(vorid.estado != VID_SEGURO);
	printf("identificación de VOR a 12 kHz: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
