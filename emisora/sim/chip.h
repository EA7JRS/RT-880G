/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Una flash P25Q32SH simulada, orden a orden, según su hoja. Para las pruebas y para la práctica del instalador */
#pragma once
#include <string.h>
#include "nor.h"
#define MB4 0x400000u
static uint8_t C[MB4], pag[256];
static struct {
	int cs, k, wel, dormida, prot, mudo, colgada, prohibidas, encima; uint8_t op, bp; uint32_t dir, id; int npag;
	uint64_t t, ocupada; uint32_t t_pag, t_bor; int32_t vida;       /* vida: bytes grabados o borrados antes del corte; -1 sin corte */
	int borrados, mal;              /* mal: CS mal llevado */
} c;
static int ocupada(void) { return c.colgada || c.t < c.ocupada; }
static void espera(uint32_t us) { c.t += us; }
static int gasta(void) { if (c.vida == 0) return 0; if (c.vida > 0) c.vida--; return 1; }
static void cs(int a)
{
	if (a && c.cs) c.mal++;
	if (a) { c.cs = 1; c.k = 0; c.npag = 0; memset(pag, 0xFF, sizeof pag); return; }
	if (!c.cs) return;
	c.cs = 0;
	if (!c.k || c.vida == 0) return;
	if (c.op == 0xAB) c.dormida = 0;
	if (c.dormida) return;
	if (c.op == 0x06 && !ocupada()) c.wel = 1;
	if (c.op == 0x02 && c.npag && !ocupada() && c.wel) {
		c.wel = 0; c.ocupada = c.t + c.t_pag;
		if (!c.prot) for (int i = 0; i < 256; i++) { const uint32_t d = (c.dir & ~255u) + i; if (pag[i] != 0xFF) { if (!gasta()) return; C[d] &= pag[i]; } }
	}
	if (c.op == 0x20 && c.k == 4 && !ocupada() && c.wel) {
		c.wel = 0; c.ocupada = c.t + c.t_bor; c.borrados++;
		if (!c.prot) for (uint32_t i = 0; i < 4096; i++) { if (!gasta()) { C[(c.dir & ~4095u) + i] = 0x5A; return; } C[(c.dir & ~4095u) + i] = 0xFF; }
	}
}
static uint8_t pasa(uint8_t v)
{
	c.t += 1;
	if (!c.cs) c.mal++;
	if (c.mudo || c.vida == 0) return 0xFF;
	const int k = c.k++;
	if (!k) {
		c.op = v;
		if (!memchr("\x02\x03\x05\x06\x20\x9F\xAB", v, 7)) c.prohibidas++;
		if (ocupada() && v != 0x05) c.encima++;
		return 0xFF;
	}
	if (c.dormida) return 0xFF;
	if (c.op == 0x05) return (uint8_t)((ocupada() ? 1 : 0) | (c.wel ? 2 : 0) | c.bp);
	if (ocupada()) return 0xFF;
	if (c.op == 0x9F) return (uint8_t)(k < 4 ? c.id >> (24 - 8 * k) : 0);
	if (c.op == 0x02 || c.op == 0x03 || c.op == 0x20) {
		if (k < 4) { c.dir = (k == 1 ? 0 : c.dir << 8) | v; return 0xFF; }
		if (c.op == 0x03) { const uint8_t r = C[c.dir % MB4]; c.dir++; return r; }
		if (c.op == 0x02) { pag[(c.dir + c.npag) & 255] = v; c.npag++; }
	}
	return 0xFF;
}
static const nor_bus_t bus = { cs, pasa, espera };
static void enciende(void)      /* el chip se queda sin corriente y vuelve */
{ c.cs = c.k = c.wel = c.dormida = 0; c.ocupada = 0; c.colgada = 0; c.vida = -1; }
