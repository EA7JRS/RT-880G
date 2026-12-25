/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El driver de la flash contra un chip simulado, orden a orden, según la hoja del P25Q32SH */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nor.h"
#include "faros.h"
static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

#define MB4 0x400000u
static uint8_t C[MB4], antes[MB4], pag[256];
static struct {
	int cs, k, wel, dormida, prot, mudo, colgada, prohibidas, encima; uint8_t op, bp; uint32_t dir, id; int npag;
	uint64_t t, ocupada; uint32_t t_pag, t_bor; int32_t vida;       /* vida: bytes grabados o borrados antes del corte; -1 sin corte */
	int borrados;
} c;
static int ocupada(void) { return c.colgada || c.t < c.ocupada; }
static void espera(uint32_t us) { c.t += us; }
static int gasta(void) { if (c.vida == 0) return 0; if (c.vida > 0) c.vida--; return 1; }
static void cs(int a)
{
	if (a && c.cs) V(!"CS ya activo");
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
	if (!c.cs) V(!"SPI sin CS");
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
static void nuevo(void)
{
	memset(&c, 0, sizeof c); c.id = 0x856016; c.t_pag = 2500; c.t_bor = 30000; c.vida = -1;
	for (uint32_t i = 0; i < MB4; i++) C[i] = i < GU_BASE ? (uint8_t)(i * 31 + (i >> 9)) : 0xFF;
	C[0] = 0x9A; memcpy(antes, C, sizeof C);
}
static int intacta(void) { return !memcmp(C, antes, GU_BASE); }

/* La zona de datos, con los VOR del mundo de verdad */
static uint8_t dat[61440]; static uint32_t ndat;
static void limpia_datos(void) { nuevo(); memset(C + GU_DATOS, 0xFF, GU_BASE - GU_DATOS); memcpy(antes, C, sizeof C); }
static int carga(uint32_t trozo) { for (uint32_t i = 0; i < ndat; i += trozo) if (!faros_carga(&nor, i, dat + i, ndat - i < trozo ? ndat - i : trozo, ndat)) return 0; return 1; }
static int fuera(void) { return !memcmp(C, antes, GU_DATOS) && !memcmp(C + GU_BASE, antes + GU_BASE, GU_FIN - GU_SECTOR - GU_BASE); }
static void datos(void)
{
	faro_t q;
	FILE *f = fopen("datos/vor.dat", "rb"); V(f != 0); if (!f) return; ndat = (uint32_t)fread(dat, 1, sizeof dat, f); fclose(f);
	/* ocupada por otro: no se toca, y lo demás se sigue guardando */
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_AJENA && !carga(1024) && fuera() && !memcmp(C + GU_DATOS, antes + GU_DATOS, GU_BASE - GU_DATOS)); V(guarda_pon(&nor, &gu_ajustes, dat, 200));
	limpia_datos(); C[GU_BASE - 1] = 0xFE; memcpy(antes, C, sizeof C); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_AJENA);
	limpia_datos(); V(nor_inicio(&bus, 1) == NOR_BIEN && !faros_inicio(&nor) && !faros_busca(113000000, "JRZ", 0, 0, 0, &q)); V(!carga(1024)); V(nor_datos(0) == NOR_NO_ESCRIBE); V(nor_datos(1) == NOR_BIEN);
	V(carga(1024) && faros_inicio(&nor) == 3656 && faros_fecha() == 20261225 && fuera() && !c.prohibidas && !c.encima); V(!nor.borra(GU_DATOS) && !nor.escribe(GU_DATOS + 300, dat, 4) && !nor.borra(GU_DATOS - 4096));
	V(faros_busca(113000000, "JRZ", 1, 3650000, -629000, &q) && !strcmp(q.nombre, "JEREZ") && q.decl10 == 0 && abs(q.lat - 3681520) < 10 && abs(q.lon + 602654) < 10); { const int r = faro_radial(&q, 3650000, -629000, 2026.98); V(r > 2100 && r < 2200); }
	V(faros_busca(113012000, "JRZ", 1, 3650000, -629000, &q)); V(!faros_busca(113050000, "JRZ", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "JR", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "TEST", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "J1Z", 1, 3650000, -629000, &q));
	V(!faros_busca(113000000, "JRZ", 1, -3650000, 629000, &q)); V(faros_busca(113000000, "JRZ", 0, 0, 0, &q));
	V(faros_busca(113700000, "SVL", 0, 0, 0, &q) && q.decl10 == 0 && !strcmp(q.nombre, "SEVILLA")); V(faros_busca(116850000, "RES", 0, 0, 0, &q) && !strcmp(q.nombre, "REUS")); V(!faros_busca(114200000, "RES", 0, 0, 0, &q)); V(faros_busca(115100000, "VTZ", 0, 0, 0, &q) && q.decl10 == 10);
	V(!faros_busca(117975000, "JRZ", 0, 0, 0, &q) && !faros_busca(107950000, "JRZ", 0, 0, 0, &q) && !faros_busca(0xFFFFFFFFu, "JRZ", 0, 0, 0, &q));
	/* otra vez encima, en trozos raros; y un bit cambiado, un trozo saltado, un total falso */
	V(carga(333)); enciende(); V(faros_inicio(&nor) == 3656); C[GU_DATOS + 9000] ^= 4; V(!faros_inicio(&nor) && !faros_busca(113000000, "JRZ", 0, 0, 0, &q)); V(carga(4096)); dat[30000] ^= 1; V(!carga(1024) && !faros_inicio(&nor)); dat[30000] ^= 1;
	V(faros_carga(&nor, 0, dat, 1024, ndat) && !faros_carga(&nor, 2048, dat + 2048, 1024, ndat)); V(!faros_carga(&nor, 0, dat, 1024, ndat + 16)); V(!faros_carga(&nor, 0, dat, 10, ndat));
	/* cortes de corriente: o están enteros o no están; la siguiente carga siempre vale */
	int con = 0, sin = 0;
	for (int k = 0; k < 40; k++) { c.vida = rand() % 130000; (void)carga(1024); enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_BIEN); const int h = faros_inicio(&nor); V(h == 0 || h == 3656); if (h) con++; else sin++; V(fuera()); }
	V(sin > 5); V(carga(1024) && fuera()); printf("cortes: %d enteros, %d sin datos\n", con, sin);
	for (int v = 0; v < 18; v++) { limpia_datos(); V(nor_inicio(&bus, 1) == NOR_BIEN); c.vida = v; nor_datos(1); enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_BIEN); }
}

int main(void)
{
	static uint8_t a[4096], b[4096];
	for (int i = 0; i < 4096; i++) a[i] = (uint8_t)(i * 7 + 1);
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_id() == 0x856016); V(nor.lee(0, b, 1) && b[0] == 0x9A);
	V(!nor_motivo(NOR_BIEN)); for (int i = 1; i <= NOR_AJENA; i++) V(nor_motivo((nor_estado_t)i) && strlen(nor_motivo((nor_estado_t)i)) < 28);
	V(nor_inicio(&bus, 1) == NOR_BIEN); V(nor_inicio(&bus, 0) == NOR_BIEN);
	/* fuera de nuestra zona, nada: ni escribir, ni borrar, ni dar la vuelta a la página, ni tocar la marca */
	static const uint32_t mala[] = { 0, 0x1000, 0x1FFF, 0x100000, GU_BASE - 1, GU_BASE - 256, GU_BASE - 4096, MB4, MB4 + 1, 0xFFFFFFFF, 0xFFFFF000, GU_FIN - GU_SECTOR };
	const int bo = c.borrados;
	for (unsigned i = 0; i < sizeof mala / sizeof *mala; i++) { V(!nor.escribe(mala[i], a, 1)); V(!nor.escribe(mala[i], a, 256)); V(!nor.borra(mala[i])); }
	V(!nor.escribe(GU_BASE + 200, a, 57)); V(!nor.escribe(GU_BASE, a, 0)); V(!nor.escribe(GU_BASE, a, 257)); V(!nor.borra(GU_BASE + 1)); V(!nor.lee(MB4 - 1, b, 2)); V(!nor.lee(MB4, b, 0)); V(!nor.lee(4, b, 0xFFFFFFFF));
	V(c.borrados == bo && intacta());
	for (uint32_t d = 0; d < MB4; d += 4096) if (d < GU_BASE || d >= GU_FIN - 4096) V(!nor.borra(d));
	/* lo normal, y escribir encima sin borrar se nota */
	V(nor.escribe(GU_BASE + 200, a, 56) && nor.lee(GU_BASE + 200, b, 56) && !memcmp(a, b, 56)); V(!nor.escribe(GU_BASE + 200, a + 1, 56)); V(nor.borra(GU_BASE) && nor.lee(GU_BASE + 200, b, 1) && b[0] == 0xFF);
	V(!c.prohibidas && !c.encima);
	/* chips más lentos que la hoja; colgado, vuelve sin quedarse parado */
	c.t_pag = 10000; c.t_bor = 400000; V(guarda_pon(&nor, &gu_mensajes, a, 3000) && guarda_lee(&nor, &gu_mensajes, b, 3000) && !memcmp(a, b, 3000)); V(nor.borra(GU_BASE));
	c.colgada = 1; const uint64_t t0 = c.t; V(!nor.escribe(GU_BASE, a, 8)); V(!nor.lee(0, b, 1)); V(c.t - t0 < 3000000);
	V(nor_inicio(&bus, 1) == NOR_OCUPADA); V(!nor.escribe(GU_BASE, a, 8));
	/* reinicio del MCU a mitad de un borrado, chip dormido, ausente, de otro tamaño, protegido */
	nuevo(); c.ocupada = 400000; V(nor_inicio(&bus, 1) == NOR_BIEN); nuevo(); c.ocupada = 900000; V(nor_inicio(&bus, 1) == NOR_BIEN); V(!c.prohibidas);
	nuevo(); c.dormida = 1; V(nor_inicio(&bus, 1) == NOR_BIEN);
	nuevo(); c.mudo = 1; V(nor_inicio(&bus, 1) == NOR_AUSENTE && !nor.escribe(GU_BASE, a, 1));
	nuevo(); c.id = 0xEF4016; V(nor_inicio(&bus, 1) == NOR_BIEN);
	nuevo(); c.id = 0xEF4015; V(nor_inicio(&bus, 1) == NOR_OTRO_TAMANO && !nor.borra(GU_BASE)); nuevo(); c.id = 0xEF4018; V(nor_inicio(&bus, 1) == NOR_OTRO_TAMANO);
	nuevo(); c.prot = 1; V(nor_inicio(&bus, 1) == NOR_NO_ESCRIBE && !nor.escribe(GU_BASE, a, 1));
	nuevo(); c.bp = 0x64; V(nor_inicio(&bus, 1) == NOR_BIEN);
	nuevo(); V(nor_inicio(&bus, 0) == NOR_NO_ESCRIBE && !memcmp(C, antes, MB4) && !nor.borra(GU_BASE));
	/* un solo bit ajeno en cualquier sitio de la zona: no se toca nada */
	for (int i = 0; i < 40; i++) {
		nuevo(); C[GU_BASE + (i < 2 ? (i ? 0x1FFFF : 0) : i < 18 ? 0x1F000 + i - 2 : rand() % 0x20000)] = i < 18 ? 0x00 : 0xFE; memcpy(antes, C, MB4);
		V(nor_inicio(&bus, 1) == NOR_AJENA && !strcmp(nor_motivo(NOR_AJENA), "NOT SAVING: FLASH IN USE")); V(!nor.escribe(GU_BASE + 512, a, 9) && !nor.borra(GU_BASE)); V(!guarda_pon(&nor, &gu_ajustes, a, 200)); V(!memcmp(C, antes, MB4));
	}
	/* corte al estrenar la zona: al volver, se acaba la marca */
	for (int v = 0; v < 18; v++) { nuevo(); if (v) { c.vida = v; nor_inicio(&bus, 1); } enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN); V(guarda_pon(&nor, &gu_ajustes, a, 200)); }
	/* cortes en cualquier punto, con el guardado entero encima del driver */
	const anillo_t *an[3] = { &gu_ajustes, &gu_vfo, &gu_mensajes };
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN);
	int viejo = 0, nuevo_ = 0;
	static uint8_t ant[4096];
	for (int k = 0; k < 1500; k++) {
		const anillo_t *r = an[k % 3];
		const int m = r->hueco - GU_CABECERA;
		for (int j = 0; j < m; j++) a[j] = (uint8_t)(k + j * 3);
		const int habia = guarda_lee(&nor, r, ant, m);
		c.vida = 1 + rand() % (m + (rand() % 4 ? 30 : 5000));
		guarda_pon(&nor, r, a, m); enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN);
		if (!guarda_lee(&nor, r, b, m)) { V(!habia); continue; }
		if (!memcmp(a, b, (size_t)m)) nuevo_++; else { viejo++; V(habia && !memcmp(ant, b, (size_t)m)); }
	}
	V(viejo > 200 && nuevo_ > 100); V(intacta() && !c.prohibidas && !c.encima);
	datos();
	printf("flash: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
