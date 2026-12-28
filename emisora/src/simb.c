/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "simb.h"
#include <string.h>
#include "carga.h"

#define POR 336u
static const flash_t *fl;
static uint16_t cuantos;
static uint32_t suma;
static uint8_t clave[SIMB_MAX][2];

static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static int cabecera(const uint8_t *c) { return !memcmp(c, "SIMB", 4) && u16(c + 4) == 1 && u16(c + 6) && u16(c + 6) <= SIMB_MAX && u32(c + 16) == guarda_crc(0, c, 16); }
int simb_inicio(const flash_t *f)
{
	uint8_t b[64];
	fl = f; cuantos = 0; suma = 0;
	if (!f->lee(GU_SIMB, b, CARGA_CAB) || !cabecera(b)) return 0;
	const uint16_t n = u16(b + 6);
	const uint32_t cr = u32(b + 12), largo = (2u + POR) * n;
	if (largo > GU_DATOS_FIN - GU_SIMB - CARGA_CAB || !f->lee(GU_SIMB + CARGA_CAB, clave, 2u * n)) return 0;
	uint32_t s = 0, d = GU_SIMB + CARGA_CAB;
	for (uint32_t q = largo; q;) { const uint32_t k = q < sizeof b ? q : (uint32_t)sizeof b; if (!f->lee(d, b, k)) return 0; s = guarda_crc(s, b, k); d += k; q -= k; }
	if (s != cr) return 0;
	cuantos = n; suma = cr;
	return n;
}
int simb_cuantos(void) { return cuantos; }
uint32_t simb_crc(void) { return suma; }
int simb_busca(int tabla, int codigo)
{
	for (int i = 0; i < cuantos; i++) if (clave[i][0] == tabla && clave[i][1] == codigo) return i;
	return -1;
}
int simb_lee(int i, simbolo_t *s)
{
	uint8_t b[32];
	if (i < 0 || i >= cuantos) return 0;
	const uint32_t d = GU_SIMB + CARGA_CAB + 2u * cuantos + POR * (uint32_t)i;
	if (!fl->lee(d, b, 32) || !fl->lee(d + 32, s->a, 16) || !fl->lee(d + 48, s->px, sizeof s->px)) return 0;
	for (int k = 0; k < 16; k++) s->c[k] = u16(b + 2 * k);
	return 1;
}
static void olvida(void) { cuantos = 0; }
static carga_t ca = { GU_SIMB, GU_DATOS_FIN, cabecera, simb_inicio, olvida, { 0 }, 0, 0, 0 };
int simb_parte(const flash_t *f, int sector, int p, const uint8_t *b) { return carga_parte(f, &ca, sector, p, b); }
