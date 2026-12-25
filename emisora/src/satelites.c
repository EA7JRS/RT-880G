/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "satelites.h"
#include "flash.h"
#include <string.h>

static const flash_t *fl;
static uint32_t donde;
static int largo;
/* sats.c pide direcciones de la DM-32; aquí son la distancia al principio de la lista */
int flash_read(uint32_t d, void *b, uint32_t n)
{
	if (!donde || d < FLASH_TLE || d - FLASH_TLE > (uint32_t)largo || n > (uint32_t)largo - (d - FLASH_TLE)) return 0;
	return fl->lee(donde + (d - FLASH_TLE), b, n);
}
void satelites_inicio(const flash_t *f)
{
	fl = f; largo = 0;
	donde = guarda_donde(f, &gu_satelites, &largo);
	sats_init();
}
/* Suma de control de una línea de elementos (la última cifra) */
static int linea(const uint8_t *l, char cual)
{
	int s = 0;
	if (l[0] != cual || l[1] != ' ') return 0;
	for (int i = 0; i < 68; i++) { if (l[i] < 32 || l[i] > 126) return 0; if (l[i] >= '0' && l[i] <= '9') s += l[i] - '0'; else if (l[i] == '-') s++; }
	return l[68] == '0' + s % 10;
}
int satelites_guarda(const flash_t *f, const void *lista, int n)
{
	const uint8_t *p = lista;
	const int k = n >= 16 ? p[4] | p[5] << 8 : 0;
	if (k < 1 || k > MAXSATS || memcmp(p, "WXTL", 4) || p[8] != 176 || n != 16 + 176 * k) return 0;
	for (int i = 0; i < k; i++) {
		const uint8_t *r = p + 16 + 176 * i;
		if (!r[0] || !linea(r + 16, '1') || !linea(r + 86, '2') || memcmp(r + 18, r + 88, 5)) return 0;        /* las dos líneas, del mismo satélite */
	}
	if (!guarda_pon(f, &gu_satelites, p, n)) return 0;
	satelites_inicio(f);
	return 1;
}
