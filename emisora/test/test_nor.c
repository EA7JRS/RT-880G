/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El driver de la flash contra un chip simulado, orden a orden, según las hojas del P25Q32SH y del W25Q32JV */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nor.h"
#include "faros.h"
#include "simb.h"
#include "enlace.h"
#include "satelites.h"
static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

#include "../sim/chip.h"
static uint8_t antes[MB4];
static void nuevo(void)
{
	memset(&c, 0, sizeof c); c.id = 0xEF4016; c.sr2 = 0x02; c.sr3 = 0x60; c.t_pag = 2500; c.t_bor = 30000; c.vida = -1;
	for (uint32_t i = 0; i < MB4; i++) C[i] = i < GU_BASE ? (uint8_t)(i * 31 + (i >> 9)) : 0xFF;
	C[0] = 0x9A; memcpy(antes, C, sizeof C);
}
static int intacta(void) { return !memcmp(C, antes, GU_BASE); }

/* La zona de datos, con los VOR del mundo de verdad */
static uint8_t dat[61440]; static uint32_t ndat;
static void limpia_datos(void) { nuevo(); memset(C + GU_DATOS, 0xFF, GU_DATOS_FIN - GU_DATOS); memcpy(antes, C, sizeof C); }
static int parte(int sector, int p) { static uint8_t b[1024]; const uint32_t d = 4096u * sector + 1024u * p; memset(b, 0xFF, sizeof b); if (d < ndat) memcpy(b, dat + d, ndat - d < 1024 ? ndat - d : 1024); return faros_parte(&nor, sector, p, b); }
static int carga(void) { const int k = (int)((ndat + 4095) / 4096); for (int i = 1; i <= k; i++) for (int p = 0; p < 4; p++) if (!parte(i % k, p)) return 0; return 1; }
static int fuera(void) { return !memcmp(C, antes, GU_DATOS) && !memcmp(C + GU_DATOS_FIN, antes + GU_DATOS_FIN, GU_BASE - GU_DATOS_FIN) && !memcmp(C + GU_BASE, antes + GU_BASE, GU_FIN - GU_SECTOR - GU_BASE); }
static void datos(void)
{
	faro_t q;
	FILE *f = fopen("datos/vor.dat", "rb"); V(f != 0); if (!f) return; ndat = (uint32_t)fread(dat, 1, sizeof dat, f); fclose(f);
	/* ocupada por otro: no se toca, y lo demás se sigue guardando */
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_AJENA && !carga() && fuera() && !memcmp(C + GU_DATOS, antes + GU_DATOS, GU_DATOS_FIN - GU_DATOS)); V(guarda_pon(&nor, &gu_ajustes, dat, 200));
	limpia_datos(); C[GU_DATOS_FIN - 1] = 0xFE; memcpy(antes, C, sizeof C); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_AJENA);
	limpia_datos(); V(nor_inicio(&bus, 1) == NOR_BIEN && !faros_inicio(&nor) && !faros_busca(113000000, "JRZ", 0, 0, 0, &q)); V(!carga()); V(nor_datos(0) == NOR_NO_ESCRIBE); V(nor_datos(1) == NOR_BIEN);
	V(carga() && faros_inicio(&nor) == 3656 && faros_fecha() == 20261225 && fuera() && !c.prohibidas && !c.encima); V(!nor.borra(GU_DATOS) && !nor.escribe(GU_DATOS + 300, dat, 4) && !nor.borra(GU_DATOS - 4096));
	V(faros_busca(113000000, "JRZ", 1, 3650000, -629000, &q) && !strcmp(q.nombre, "JEREZ") && q.decl10 == 0 && abs(q.lat - 3681520) < 10 && abs(q.lon + 602654) < 10); { const int r = faro_radial(&q, 3650000, -629000, 2026.98); V(r > 2100 && r < 2200); }
	V(faros_busca(113012000, "JRZ", 1, 3650000, -629000, &q)); V(!faros_busca(113050000, "JRZ", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "JR", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "TEST", 1, 3650000, -629000, &q)); V(!faros_busca(113000000, "J1Z", 1, 3650000, -629000, &q));
	V(!faros_busca(113000000, "JRZ", 1, -3650000, 629000, &q)); V(faros_busca(113000000, "JRZ", 0, 0, 0, &q));
	V(faros_busca(113700000, "SVL", 0, 0, 0, &q) && q.decl10 == 0 && !strcmp(q.nombre, "SEVILLA")); V(faros_busca(116850000, "RES", 0, 0, 0, &q) && !strcmp(q.nombre, "REUS")); V(!faros_busca(114200000, "RES", 0, 0, 0, &q)); V(faros_busca(115100000, "VTZ", 0, 0, 0, &q) && q.decl10 == 10);
	V(!faros_busca(117975000, "JRZ", 0, 0, 0, &q) && !faros_busca(107950000, "JRZ", 0, 0, 0, &q) && !faros_busca(0xFFFFFFFFu, "JRZ", 0, 0, 0, &q));
	/* otra vez encima, en trozos raros; y un bit cambiado, un trozo saltado, un total falso */
	V(carga()); enciende(); V(faros_inicio(&nor) == 3656); C[GU_DATOS + 9000] ^= 4; V(!faros_inicio(&nor) && !faros_busca(113000000, "JRZ", 0, 0, 0, &q)); V(carga()); dat[30000] ^= 1; V(!carga() && !faros_inicio(&nor)); dat[30000] ^= 1;
	/* partes repetidas (se perdió la respuesta), saltadas, fuera de sitio y una cabecera falsa */
	V(parte(3, 0) && parte(3, 0) && parte(3, 1) && parte(3, 1) && !parte(3, 3) && !parte(3, 2) && !parte(15, 0) && !parte(-1, 0) && !parte(2, 4) && !parte(2, 1)); V(carga());
	dat[6] ^= 1; V(parte(0, 0) == 0); dat[6] ^= 1; V(carga());
	/* cortes de corriente: o están enteros o no están; la siguiente carga siempre vale */
	int con = 0, sin = 0;
	for (int k = 0; k < 40; k++) { c.vida = rand() % 130000; (void)carga(); enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_BIEN); const int h = faros_inicio(&nor); V(h == 0 || h == 3656); if (h) con++; else sin++; V(fuera()); }
	V(sin > 5); V(carga() && fuera()); printf("cortes: %d enteros, %d sin datos\n", con, sin);
	for (int v = 0; v < 18; v++) { limpia_datos(); V(nor_inicio(&bus, 1) == NOR_BIEN); c.vida = v; nor_datos(1); enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_datos(1) == NOR_BIEN); }
}

/* El cable: las tramas, con basura, cortes y órdenes que no existen */
static uint8_t sale[200]; static int nsale, npc;
static void envia(const uint8_t *p, int k) { npc++; nsale = k; memcpy(sale, p, (size_t)k); }
static int con_bateria(void) { return 1; }
static int sin_bateria(void) { return 0; }
static int trama(char o, const uint8_t *p, int k, int rompe)     /* 1: contestó */
{
	uint8_t s = (uint8_t)(o + (k & 255) + (k >> 8)); npc = 0;
	const uint8_t h[5] = { 0xAB, 0xCD, (uint8_t)o, (uint8_t)k, (uint8_t)(k >> 8) };
	for (int i = 0; i < 5; i++) enlace_byte(h[i]);
	for (int i = 0; i < k; i++) { s += p[i]; enlace_byte(p[i]); }
	enlace_byte((uint8_t)(s + rompe));
	if (!npc) return 0;
	uint8_t q = 0; for (int i = 2; i < nsale - 1; i++) q += sale[i];
	return sale[0] == 0xAB && sale[1] == 0xCD && sale[2] == (o | 0x80) && (sale[3] | sale[4] << 8) == nsale - 6 && q == sale[nsale - 1];
}
static int pon_vor(int si, int p) { static uint8_t b[1027]; const uint32_t d = 4096u * si + 1024u * p; memset(b, 0xFF, sizeof b); b[0] = (uint8_t)si; b[1] = 0; b[2] = (uint8_t)p; if (d < ndat) memcpy(b + 3, dat + d, ndat - d < 1024 ? ndat - d : 1024); return trama('v', b, 1027, 0) ? sale[5] : -1; }
static uint8_t sim[16 * 4096];
static uint32_t nsim;
static int pon_sim(int si, int p) { static uint8_t b[1027]; b[0] = (uint8_t)si; b[1] = 0; b[2] = (uint8_t)p; memcpy(b + 3, sim + 4096u * si + 1024u * p, 1024); return trama('s', b, 1027, 0) ? sale[5] : -1; }
/* los símbolos APRS: por el cable, junto a los VOR sin pisarlos, y uno roto no vale */
static void simbolos(void)
{
	const enlace_placa_t pl = { "RT-880G prueba", envia, con_bateria };
	FILE *f = fopen("datos/simbolos.dat", "rb"); V(f != 0); if (!f) return;
	memset(sim, 0xFF, sizeof sim); nsim = (uint32_t)fread(sim, 1, sizeof sim, f); fclose(f);
	const int k = (int)((nsim + 4095) / 4096);
	V(simb_inicio(&nor) == 0 && simb_busca(0, '>') < 0 && faros_inicio(&nor) == 3656);
	enlace_inicio(&pl, NOR_BIEN);
	int bien = 1; for (int i = 1; i <= k; i++) for (int p = 0; p < 4; p++) { bien &= pon_sim(i % k, p) == ENL_BIEN; if (i == 2 && p == 1) V(strstr(enlace_nota(), "SYMBOLS") != 0); }
	V(bien && simb_cuantos() == 74 && faros_inicio(&nor) == 3656 && fuera());
	V(trama('I', 0, 0, 0) && (sale[5 + 30] | sale[5 + 31] << 8) == 74); { uint32_t cr; memcpy(&cr, sale + 5 + 44, 4); V(!memcmp(&cr, sim + 12, 4) && cr == simb_crc()); }
	simbolo_t q; const int i = simb_busca(0, '>');
	V(i >= 0 && simb_lee(i, &q) && simb_busca(1, '>') >= 0 && simb_busca(0, 'z') < 0 && !simb_lee(74, &q) && !simb_lee(-1, &q));
	{ const uint8_t *r = sim + 20 + 2 * 74 + 336u * (uint32_t)i; V(q.c[3] == (r[6] | r[7] << 8) && !memcmp(q.a, r + 32, 16) && !memcmp(q.px, r + 48, sizeof q.px)); }
	enciende(); V(nor_inicio(&bus, 1) == NOR_BIEN && simb_inicio(&nor) == 74);
	C[GU_SIMB + 9000] ^= 8; V(!simb_inicio(&nor) && simb_busca(0, '>') < 0); C[GU_SIMB + 9000] ^= 8; V(simb_inicio(&nor) == 74);
	sim[5000] ^= 1; V(pon_sim(0, 0) == ENL_BIEN && !simb_cuantos()); bien = 1; for (int s2 = 1; s2 <= k; s2++) for (int p = 0; p < 4; p++) bien &= pon_sim(s2 % k, p) == ENL_BIEN || (s2 == k && p == 3);
	V(!simb_cuantos() && faros_inicio(&nor) == 3656); sim[5000] ^= 1;
	for (int s2 = 1; s2 <= k; s2++) for (int p = 0; p < 4; p++) (void)pon_sim(s2 % k, p);
	V(simb_cuantos() == 74 && fuera() && !c.prohibidas && !c.encima);
}
static void cable(void)
{
	const enlace_placa_t pl = { "RT-880G prueba", envia, con_bateria }, pb = { "RT-880G prueba", envia, sin_bateria };
	limpia_datos(); nor_inicio(&bus, 1); faros_inicio(&nor); satelites_inicio(&nor); enlace_inicio(&pl, NOR_BIEN);
	V(trama('I', 0, 0, 0) && !strcmp((char *)sale + 5, "RT-880G prueba") && sale[5 + 24] == 1 && sale[5 + 25] == NOR_BIEN && sale[5 + 26] == NOR_NO_ESCRIBE && !sale[5 + 28] && !sale[5 + 27]); V(fuera());
	V(!trama('I', 0, 0, 1)); V(!trama('W', dat, 6, 0) && !trama('C', dat, 1, 0) && !trama('v', dat, 100, 0) && !trama('I', dat, 1, 0));
	const int k = (int)((ndat + 4095) / 4096);
	enlace_inicio(&pb, NOR_BIEN); V(pon_vor(1, 0) == ENL_BATERIA); V(fuera());
	enlace_inicio(&pl, NOR_BIEN);
	int bien = 1; for (int i = 1; i <= k; i++) for (int p = 0; p < 4; p++) { bien &= pon_vor(i % k, p) == ENL_BIEN; if (i == 4 && p == 2) { bien &= pon_vor(4, 2) == ENL_BIEN; V(strstr(enlace_nota(), "VOR") != 0); } }
	V(bien); V(trama('I', 0, 0, 0) && (sale[33] | sale[34] << 8) == 3656 && sale[5 + 26] == NOR_BIEN); { uint32_t cr; memcpy(&cr, sale + 5 + 36, 4); V(!memcmp(&cr, dat + 12, 4)); }
	/* basura entre medias, una trama a medias y el tiempo que la deja caer */
	for (int i = 0; i < 300000; i++) enlace_byte((uint8_t)(rand() >> 7));
	enlace_tic(400); V(trama('I', 0, 0, 0)); V(fuera() && faros_inicio(&nor) == 3656);
	enlace_byte(0xAB); enlace_byte(0xCD); enlace_byte('v'); enlace_byte(3); enlace_byte(4); enlace_byte(1); enlace_tic(100); enlace_tic(400); V(trama('I', 0, 0, 0));
	enlace_byte(0xAB); V(trama('I', 0, 0, 0));
	simbolos(); enlace_inicio(&pl, NOR_BIEN);
	/* satélites: una lista de verdad, otra con una cifra cambiada */
	static uint8_t l[16 + 176]; memset(l, 0, sizeof l); memcpy(l, "WXTL", 4); l[4] = 1; l[8] = 176; memcpy(l + 16, "ISS", 3);
	memcpy(l + 32, "1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927", 69); memcpy(l + 102, "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537", 69);
	V(trama('u', l, sizeof l, 0) && sale[5] == ENL_BIEN && nsats == 1); V(trama('I', 0, 0, 0) && sale[5 + 27] == 1); l[60]++; V(trama('u', l, sizeof l, 0) && sale[5] == ENL_MAL && nsats == 1);
	/* la zona de los VOR ocupada por otro: se dice, y no se toca */
	nuevo(); nor_inicio(&bus, 1); faros_inicio(&nor); satelites_inicio(&nor); enlace_inicio(&pl, NOR_BIEN); V(pon_vor(1, 0) == ENL_AJENA); V(trama('I', 0, 0, 0) && sale[5 + 26] == NOR_AJENA); V(!memcmp(C + GU_DATOS, antes + GU_DATOS, GU_DATOS_FIN - GU_DATOS));
	V(!c.mal && !c.prohibidas && !c.encima);
}

int main(void)
{
	static uint8_t a[4096], b[4096];
	for (int i = 0; i < 4096; i++) a[i] = (uint8_t)(i * 7 + 1);
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN && nor_id() == 0xEF4016 && (c.bp & 0xFC) == 0x68 && c.bp_nv == 0); V(nor.lee(0, b, 1) && b[0] == 0x9A);
	V(!nor_motivo(NOR_BIEN)); for (int i = 1; i <= NOR_SIN_PROTECCION; i++) V(nor_motivo((nor_estado_t)i) && strlen(nor_motivo((nor_estado_t)i)) < 28);
	V(nor_inicio(&bus, 1) == NOR_BIEN); V(nor_inicio(&bus, 0) == NOR_NO_ESCRIBE && !nor.borra(GU_BASE)); V(nor_inicio(&bus, 1) == NOR_BIEN);
	/* la calibración, protegida por el chip: aunque el driver se equivocara, ni se borra ni se escribe */
	{ const uint32_t dc[] = { 0, 0x0FFF, 0x1000, 0x1FFF }; const int bo0 = c.borrados;
	  for (unsigned i = 0; i < 4; i++) { V(protegida(dc[i])); c.ocupada = 0; c.wel = 1; c.op = 0x20; c.dir = dc[i]; c.cs = 1; c.k = 4; cs(0); }
	  V(intacta() && c.borrados == bo0 + 4); V(!protegida(0x2000) && !protegida(GU_BASE) && !protegida(GU_FIN - 1)); }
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
	/* protección: solo Winbond, solo volátil, y se comprueba que funciona antes de guardar nada */
	nuevo(); c.id = 0x856016; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && !c.sr_escrito && !nor.escribe(GU_BASE, a, 1) && !strcmp(nor_motivo(NOR_SIN_PROTECCION), "NOT SAVING: NO PROTECTION"));
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN); enciende(); V(c.bp == 0 && nor_inicio(&bus, 1) == NOR_BIEN && c.bp == 0x68);   /* al apagar se va */
	nuevo(); c.sin_proteccion = 1; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && c.bp == 0 && !nor.escribe(GU_BASE, a, 1));
	  enciende(); c.sin_proteccion = 0; V(nor_inicio(&bus, 1) == NOR_BIEN);  /* la marca quedó como estaba: la zona sigue siendo nuestra */
	nuevo(); c.sr2 = 0x42; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && !c.sr_escrito);       /* CMP */
	nuevo(); c.sr3 = 0x64; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && !c.sr_escrito);       /* WPS */
	nuevo(); c.bp = c.bp_nv = 0x80; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && !c.sr_escrito); /* SRP */
	nuevo(); c.bp = c.bp_nv = 0x24; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION);                  /* otra protección: 64 KB abajo */
	nuevo(); c.antiguo = 1; V(nor_inicio(&bus, 1) == NOR_SIN_PROTECCION && c.bp == 0 && c.sr_escrito == 2);    /* QE borrado al escribir el 1: se ve y se deja */
	nuevo(); V(nor_inicio(&bus, 1) == NOR_BIEN && !c.prohibidas && c.bp_nv == 0 && !c.sin_cal);   /* la marca, ya con la calibración protegida */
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
	V(viejo > 200 && nuevo_ > 100); V(intacta() && !c.prohibidas && !c.encima && !c.sin_cal);
	datos();
	cable();
	printf("flash: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
