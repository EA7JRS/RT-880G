/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Una flash simulada, orden a orden: la del P25Q32SH según su hoja, y la protección por bloques y la escritura volátil del
 * registro 1 del W25Q32JV (rev. I, §7.1 y tablas de protección). Para las pruebas y para la práctica del instalador */
#pragma once
#include <string.h>
#include "nor.h"
#define MB4 0x400000u
static uint8_t C[MB4], pag[256];
static struct {
	int cs, k, wel, dormida, prot, mudo, colgada, prohibidas, encima; uint8_t op, bp; uint32_t dir, id; int npag;
	uint64_t t, ocupada; uint32_t t_pag, t_bor; int32_t vida;       /* vida: bytes grabados o borrados antes del corte; -1 sin corte */
	int borrados, mal;              /* mal: CS mal llevado */
	uint8_t bp_nv, sr2, sr3, vwel, ultima, dato1, antiguo;   /* bp: registro 1 (BP, TB, SEC, SRP) volátil; bp_nv, el de encendido */
	int sr_escrito, sin_proteccion, sin_cal;                 /* sin_cal: grabados o borrados con la calibración sin proteger */                          /* sin_proteccion: un chip que acepta los BP y no protege */
} c;
/* ¿Protegida la dirección con el registro 1 (CMP = 0)? SEC 1: 4 a 32 KB; SEC 0: 64 KB a todo; TB 1: desde abajo */
static int protegida_bp(uint32_t d)
{
	const unsigned b = c.bp >> 2 & 7u, tb = c.bp >> 5 & 1u, sec = c.bp >> 6 & 1u;
	if (!b) return 0;
	const uint32_t tam = sec ? 4096u << (b > 4 ? 3 : b - 1) : b == 7 ? MB4 : 65536u << (b - 1);
	return tb ? d < tam : d >= MB4 - tam;
}
static int protegida(uint32_t d) { return !c.sin_proteccion && protegida_bp(d); }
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
	{ const uint8_t op = c.op, ant = c.ultima; c.ultima = op;
	  if (op == 0x50 && !ocupada()) { c.vwel = 1; return; }
	  if (op == 0x01 && c.k >= 2 && !ocupada() && (c.vwel || c.wel)) {
		if (!(ant == 0x50 && c.vwel)) c.bp_nv = c.dato1 & 0xFC;       /* escritura no volátil (con 06): se queda al apagar */
		c.bp = c.dato1 & 0xFC; c.sr_escrito++; c.wel = 0;
		if (c.k == 2 && c.antiguo) c.sr2 &= (uint8_t)~0x42u;           /* generaciones viejas: 01 de 8 bits borra QE y CMP */
	  }
	  c.vwel = 0; }
	if (c.op == 0x06 && !ocupada()) c.wel = 1;
	if (c.op == 0x02 && c.npag && !ocupada() && c.wel) {
		c.wel = 0; c.ocupada = c.t + c.t_pag;
		if (!c.prot && !protegida(c.dir)) { if (!protegida_bp(0) || !protegida_bp(0x1FFF)) c.sin_cal++; }
		if (!c.prot && !protegida(c.dir)) for (int i = 0; i < 256; i++) { const uint32_t d = (c.dir & ~255u) + i; if (pag[i] != 0xFF) { if (!gasta()) return; C[d] &= pag[i]; } }
	}
	if (c.op == 0x20 && c.k == 4 && !ocupada() && c.wel) {
		c.wel = 0; c.ocupada = c.t + c.t_bor; c.borrados++;
		if (!c.prot && !protegida(c.dir & ~4095u)) { if (!protegida_bp(0) || !protegida_bp(0x1FFF)) c.sin_cal++; }
		if (!c.prot && !protegida(c.dir & ~4095u)) for (uint32_t i = 0; i < 4096; i++) { if (!gasta()) { C[(c.dir & ~4095u) + i] = 0x5A; return; } C[(c.dir & ~4095u) + i] = 0xFF; }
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
		if (!memchr("\x01\x02\x03\x05\x06\x15\x20\x35\x50\x9F\xAB", v, 11)) c.prohibidas++;
		if (v == 0x01 && c.ultima != 0x50) c.prohibidas++;              /* el registro 1, nunca de forma permanente */
		if (ocupada() && v != 0x05) c.encima++;
		return 0xFF;
	}
	if (c.dormida) return 0xFF;
	if (c.op == 0x05) return (uint8_t)((ocupada() ? 1 : 0) | (c.wel ? 2 : 0) | c.bp);
	if (c.op == 0x35) return c.sr2;
	if (c.op == 0x15) return c.sr3;
	if (c.op == 0x01) { if (k == 1) c.dato1 = v; else c.prohibidas++; return 0xFF; }  /* el registro 2, nunca */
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
{ c.cs = c.k = c.wel = c.dormida = 0; c.ocupada = 0; c.colgada = 0; c.vida = -1; c.bp = c.bp_nv; c.vwel = 0; c.ultima = 0; }
