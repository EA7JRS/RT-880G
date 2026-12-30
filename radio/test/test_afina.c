/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El HICK afinado con el GPS, contra un reloj simulado: error inicial, paso de HICKTRIM de 0,25 % (con un 20 % de
 * dispersión, como «valor de diseño»), retraso al leer el puerto serie de hasta 2 ms y ráfagas que faltan. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/afina.h"

static int n, fallos;
#define V(c) do { n++; if (!(c)) { fallos++; printf("FALLA línea %d: %s\n", __LINE__, #c); } } while (0)

/* Hasta «segundos» del GPS con el HICK a «ppm» del nominal. Devuelve el error final en ppm. */
static double corre(double ppm, double paso_real, int segundos, int faltan, int *cambios, int *trim)
{
	afina_t a = { 0 };
	const double por_s = 120e6;
	double t = 0;                                              /* ciclos de la radio desde el arranque */
	*cambios = 0;
	for (int s = 0; s < segundos; s++) {
		t += por_s * (1 + ppm * 1e-6);                         /* un segundo del GPS, en ciclos de la radio */
		if (faltan && rand() % faltan == 0) continue;          /* una ráfaga que no se vio */
		const double tarde = (rand() % 2000) * 1e-6 * por_s;   /* hasta 2 ms leyendo el puerto */
		const int p = afina_rafaga(&a, (uint32_t)(uint64_t)(t + tarde), (uint32_t)por_s);
		if (p) { (*cambios)++; *trim += p; ppm += p * paso_real; }
	}
	return ppm;
}

int main(void)
{
	int c, trim;
	srand(7);
	static const double inicial[] = { 0, 800, -1400, 6000, -9000, 20000, -20000, 2400, -2600 };
	for (unsigned i = 0; i < sizeof inicial / sizeof *inicial; i++)
		for (int k = 0; k < 3; k++) {
			const double paso = 2500 * (k == 0 ? 1.0 : k == 1 ? 0.8 : 1.2);
			trim = 0;
			const double f = corre(inicial[i], paso, 900, 0, &c, &trim);
			V(f > -1900 && f < 1900);                          /* dentro de unos ±0,19 % aun con el paso un 20 % distinto */
			if (inicial[i] > -AFINA_MARGEN_PPM && inicial[i] < AFINA_MARGEN_PPM) V(c == 0);   /* ya bien: no se toca */
			if (inicial[i] > 0) V(trim <= 0); else V(trim >= 0);  /* rápido, se baja; lento, se sube */
		}
	trim = 0; V(corre(6000, 2500, 300, 0, &c, &trim) < 1500 && c >= 1 && trim == -2);  /* 0,6 %: dos pasos abajo en el primer minuto */
	trim = 0; { const double f = corre(-7000, 2500, 900, 5, &c, &trim); V(f > -1900 && f < 1900 && trim == 3); }   /* faltan ráfagas */
	/* basura: ráfagas a destiempo o un GPS a otro ritmo no cambian nada */
	{ afina_t a = { 0 }; int p = 0; uint32_t t = 0;
	  for (int s = 0; s < 2000; s++) { t += 60000000u + (uint32_t)(rand() % 50000000); p |= afina_rafaga(&a, t, 120000000u); }
	  V(p == 0); }
	{ afina_t a = { 0 }; int p = 0; uint32_t t = 0;                 /* cada 0,5 s (dos frases por segundo) */
	  for (int s = 0; s < 2000; s++) { t += 60000000u; p |= afina_rafaga(&a, t, 120000000u); }
	  V(p == 0); }
	{ afina_t a = { 0 }; int p = 0; uint32_t t = 0xFFFF0000u;       /* vuelta del contador de ciclos */
	  for (int s = 0; s < 61; s++) { t += 120000000u + 120000000u / 100u; p = afina_rafaga(&a, t, 120000000u); }
	  V(p == -4 && a.error_ppm > 9900 && a.error_ppm < 10100); }
	printf("HICK afinado con el GPS: %d comprobaciones, %d fallos\n", n, fallos);
	return fallos != 0;
}
