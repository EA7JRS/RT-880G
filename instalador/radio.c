/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La radio de práctica del instalador: el código de verdad del cable y de la flash, sobre un chip simulado */
#include "../emisora/sim/chip.h"
#include "enlace.h"
#include "faros.h"
#include "simb.h"
#include "satelites.h"
#define WEB(n) __attribute__((export_name(#n)))
static uint8_t sale[4096];
static int nsale, pila = 1;
static void envia(const uint8_t *b, int n) { if (nsale + n <= (int)sizeof sale) { memcpy(sale + nsale, b, (size_t)n); nsale += n; } }
static int bateria(void) { return pila; }
static const enlace_placa_t placa = { "RT-880G PRACTICE", envia, bateria };
WEB(enciende_) int enciende_(int puede)
{
	enciende();
	pila = puede;
	const nor_estado_t e = nor_inicio(&bus, puede);
	satelites_inicio(&nor); simb_inicio(&nor);
	enlace_inicio(&placa, e);
	return faros_inicio(&nor);
}
/* lo de fábrica: todo menos nuestras dos zonas */
static int fabrica(uint32_t i) { return i < GU_DATOS || (i >= GU_DATOS_FIN && i < GU_BASE); }
/* ocupada: hay algo de fábrica donde irían los VOR */
WEB(nueva) int nueva(int ocupada_)
{
	memset(&c, 0, sizeof c);
	c.id = 0xEF4016; c.sr2 = 0x02; c.sr3 = 0x60; c.t_pag = 2500; c.t_bor = 30000; c.vida = -1;   /* la de la RT-880G de Manuel */
	memset(C, 0xFF, sizeof C);
	for (uint32_t i = 0; i < GU_BASE; i++) if (fabrica(i)) C[i] = (uint8_t)(i * 31 + (i >> 9));
	if (ocupada_) C[GU_DATOS + 5000] = 0x11;
	return enciende_(1);
}
WEB(recibe) void recibe(int b) { if (c.vida) enlace_byte((uint8_t)b); }
WEB(tic) void tic(int ms) { enlace_tic((uint32_t)ms); }
WEB(corta) void corta(int bytes) { c.vida = bytes; }     /* se va la corriente después de grabar o borrar tantos */
WEB(viva) int viva(void) { return c.vida != 0; }
WEB(salida) uint8_t *salida(void) { return sale; }
WEB(coge) int coge(void) { const int n = nsale; nsale = 0; return n; }
WEB(sat) const char *sat(int i) { return i < nsats ? satdefs[i].name : 0; }
WEB(simbolos) int simbolos(void) { return simb_cuantos(); }
WEB(baja) uint32_t baja(int i) { return i < nsats ? satdefs[i].down : 0; }
/* fuera de nuestras dos zonas no ha cambiado nada, y el chip no ha visto órdenes raras */
WEB(limpia) int limpia(void) { for (uint32_t i = 0; i < GU_BASE; i++) if (fabrica(i) && C[i] != (uint8_t)(i * 31 + (i >> 9))) return 0; return !c.mal && !c.prohibidas && !c.encima; }
