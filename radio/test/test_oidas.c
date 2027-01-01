/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las tramas oídas para la traza: direcciones, último digipeater y la espera */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/oidas.h"
#include "ax25.h"
static int n;
#define V(c) do { n++; if (!(c)) { printf("FALLO línea %d: %s\n", __LINE__, #c); exit(1); } } while (0)
static char de[10], via[10];
static bool lee(const char *t, oida_t *o) { uint8_t f[AX25_MAX]; const int k = ax25_from_tnc2(t, f, sizeof f); V(k > 0); const bool b = oidas_lee(o, f, k); oidas_nombre(o->de, de); oidas_nombre(o->via, via); return b; }
int main(void)
{
	oida_t o;
	V(lee("EA7JRS-9>APLJRT,WIDE1-1,WIDE2-1:!3615.20N/00702.60W>", &o) && !strcmp(de, "EA7JRS-9") && !via[0] && o.metros == -1);
	V(lee("EA7JRS-15>APLJRT,ED7YAA-3*,WIDE2-1:>x", &o) && !strcmp(de, "EA7JRS-15") && !strcmp(via, "ED7YAA-3"));
	V(lee("EA7JRS>APLJRT,ED7YAA-3,ED7ZAB-10*,WIDE2-1:>x", &o) && !strcmp(de, "EA7JRS") && !strcmp(via, "ED7ZAB-10"));
	V(lee("EA7JRS>APLJRT:>x", &o) && !via[0]);
	uint8_t b[400];
	V(!oidas_lee(&o, b, 0) && !oidas_lee(&o, b, 14));
	srand(7);       /* bytes al azar y cortados: nunca se sale */
	for (int i = 0; i < 200000; i++) {
		const int k = rand() % 331;
		uint8_t *p = malloc((size_t)k + 1);
		for (int j = 0; j < k; j++) p[j] = (uint8_t)rand();
		oidas_lee(&o, p, k); oidas_nombre(o.de, de); oidas_nombre(o.via, via);
		V(strlen(de) < 10 && strlen(via) < 10);
		free(p);
	}
	oidas_t q; memset(&q, 0, sizeof q);
	for (int i = 0; i < OIDAS_N + 1; i++) { memset(&o, 0, sizeof o); o.ms = (uint16_t)(65500 + i * 100); o.len = (uint16_t)i; V(oidas_mete(&q, &o) == (i < OIDAS_N)); }       /* el reloj da la vuelta */
	V(!oidas_saca(&q, 65500 + OIDAS_TARDE_MS - 1, false, &o) && oidas_saca(&q, 65500 + OIDAS_TARDE_MS, false, &o) && o.len == 0);
	V(!oidas_saca(&q, 65500 + OIDAS_TARDE_MS, false, &o) && oidas_saca(&q, 65500, true, &o) && o.len == 1 && !oidas_saca(&q, 0, true, &o));
	printf("oidas: %d comprobaciones, 0 fallos\n", n);
	return 0;
}
