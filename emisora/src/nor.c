/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "nor.h"
#include <string.h>

enum { O_ESCRIBE = 0x02, O_LEE = 0x03, O_ESTADO = 0x05, O_PERMISO = 0x06, O_BORRA4K = 0x20, O_ID = 0x9F, O_DESPIERTA = 0xAB,
       O_ESTADO2 = 0x35, O_ESTADO3 = 0x15, O_VOLATIL = 0x50, O_PON_ESTADO = 0x01 };
/* Protección por hardware del W25Q32JV (07-flash-w25q32.md), siempre volátil (50 y luego 01 con un byte): se pierde al apagar.
 * 0x68 = SEC 1, TB 1, BP 010: 0x000000–0x001FFF, la calibración y lo que usa la herramienta de fábrica en 0x1000.
 * 0x44 = SEC 1, TB 0, BP 001: el último sector, el de nuestra marca, para comprobar que la protección funciona. */
#define PROT_CAL    0x68u
#define PROT_PRUEBA 0x44u
#define TOPE 0x400000u
#define DIR_MARCA (GU_FIN - GU_SECTOR)  /* el último sector dice que la zona es nuestra */
static const uint8_t marca[16] = { 'R', 'T', '8', '8', '0', 'G', ' ', 'E', 'A', '7', 'J', 'R', 'S', ' ', 'v', '1' };
static const uint8_t marca_d[16] = { 'R', 'T', '8', '8', '0', 'G', ' ', 'E', 'A', '7', 'J', 'R', 'S', ' ', 'd', '1' };     /* en el primer sector de la de datos */

static const nor_bus_t *b;
static uint32_t id;
static uint8_t abierta, datos;  /* 1: se puede escribir */

static void suelta(void) { b->cs(0); b->espera_us(1); }
static uint8_t estado(uint8_t o) { b->cs(1); b->pasa(o); const uint8_t v = b->pasa(0); suelta(); return v; }
static void orden(uint8_t o) { b->cs(1); b->pasa(o); suelta(); }
static void orden_en(uint8_t o, uint32_t d) { b->cs(1); b->pasa(o); b->pasa((uint8_t)(d >> 16)); b->pasa((uint8_t)(d >> 8)); b->pasa((uint8_t)d); }
/* Por BUSY y con tope: los compatibles tardan más que la hoja. Un chip mudo da FF, que parece ocupado, y acaba en el tope */
static int libre(uint32_t ms)
{
	for (uint32_t i = 0; i <= ms * 10u; i++) { if (!(estado(O_ESTADO) & 1u)) return 1; b->espera_us(100); }
	return 0;
}
static int lee(uint32_t d, void *v, uint32_t n)
{
	uint8_t *p = v;
	if (!b || d >= TOPE || n > TOPE - d || !libre(1000)) return 0;
	orden_en(O_LEE, d);
	while (n--) *p++ = b->pasa(0);
	suelta();
	return 1;
}
static int nuestra(uint32_t d, uint32_t n) { return n && ((d >= GU_BASE && d < GU_FIN && n <= GU_FIN - d) || (d >= GU_DATOS && d < GU_DATOS_FIN && n <= GU_DATOS_FIN - d)); }
/* la zona está abierta, y no es su marca */
static int vale(uint32_t d) { return d >= GU_BASE ? abierta && d < DIR_MARCA : datos && d >= GU_DATOS + GU_SECTOR && d < GU_DATOS_FIN; }
static int permiso(void)
{
	if (!libre(1000)) return 0;
	orden(O_PERMISO);
	b->espera_us(10);
	return (estado(O_ESTADO) & 3u) == 2u;   /* permiso dado y sin trabajo a medias */
}
static int programa(uint32_t d, const void *v, uint32_t n)
{
	const uint8_t *p = v;
	uint8_t q[32];
	if (!nuestra(d, n) || (d & 255u) + n > 256u || !permiso()) return 0;
	orden_en(O_ESCRIBE, d);
	for (uint32_t i = 0; i < n; i++) b->pasa(p[i]);
	suelta();
	b->espera_us(100);
	if (!libre(50)) return 0;
	for (uint32_t i = 0; i < n; i += sizeof q) {
		const uint32_t k = n - i < sizeof q ? n - i : (uint32_t)sizeof q;
		if (!lee(d + i, q, k) || memcmp(q, p + i, k)) return 0;
	}
	return 1;
}
/* El registro 1, de forma volátil, y releído */
static int pon_estado(uint8_t v)
{
	if (!libre(50)) return 0;
	orden(O_VOLATIL);
	b->cs(1); b->pasa(O_PON_ESTADO); b->pasa(v); suelta();
	b->espera_us(50);
	return libre(50) && (estado(O_ESTADO) & 0xFCu) == v;
}
static int blanco(uint32_t d, uint32_t n)
{
	uint8_t q[64];
	for (; n; d += sizeof q, n -= (uint32_t)sizeof q) { if (!lee(d, q, sizeof q)) return 0; for (unsigned i = 0; i < sizeof q; i++) if (q[i] != 0xFF) return 0; }
	return 1;
}
static int escribe(uint32_t d, const void *v, uint32_t n) { return nuestra(d, n) && vale(d) && programa(d, v, n); }
static int borra_sector(uint32_t d)
{
	if (!nuestra(d, GU_SECTOR) || d % GU_SECTOR || !permiso()) return 0;
	orden_en(O_BORRA4K, d);
	suelta();
	b->espera_us(100);
	return libre(1000) && blanco(d, GU_SECTOR);
}
static int borra(uint32_t d)
{
	if (!nuestra(d, GU_SECTOR) || !vale(d) || d % GU_SECTOR || !permiso()) return 0;
	orden_en(O_BORRA4K, d);
	suelta();
	b->espera_us(100);
	return libre(1000) && blanco(d, GU_SECTOR);
}
const flash_t nor = { lee, escribe, borra };
uint32_t nor_id(void) { return id; }

static uint32_t identifica(void)
{
	uint32_t v = 0;
	b->cs(1); b->pasa(O_ID);
	for (int i = 0; i < 3; i++) v = v << 8 | b->pasa(0);
	suelta();
	return v;
}
static int hay(uint32_t v) { return v != 0 && v != 0xFFFFFFu; }
/* ¿Es nuestra la zona? m: el sector de su marca; de..a: el resto */
static nor_estado_t estrena(uint32_t m, const uint8_t *mk, uint32_t de, uint32_t a, int puede)
{
	uint8_t q[256];
	if (!lee(m, q, sizeof q)) return NOR_OCUPADA;
	if (!memcmp(q, mk, sizeof marca)) return NOR_BIEN;
	/* Sin estrenar: todo en blanco, salvo quizá una marca que se quedó a medias */
	for (unsigned i = 0; i < sizeof q; i++) if (i < sizeof marca ? (q[i] & mk[i]) != mk[i] : q[i] != 0xFF) return NOR_AJENA;
	if (!blanco(m + 256u, GU_SECTOR - 256u) || !blanco(de, a - de)) return NOR_AJENA;
	if (!puede) return NOR_NO_ESCRIBE;
	return programa(m, mk, sizeof marca) ? NOR_BIEN : NOR_NO_ESCRIBE;
}
/* Antes de abrir la zona: la calibración protegida por el propio chip, como segunda barrera tras la de nuestras zonas.
 * Solo en Winbond (el de la RT-880G de Manuel): en otros, 01 con un byte podría borrar QE y CMP del registro 2.
 * Primero se protege el último sector y se intenta poner a 0 su último byte: si cambia, la protección no funciona, se
 * deja la marca como estaba y no se guarda. */
static nor_estado_t protege(int con_marca)
{
	if ((id >> 16) != 0xEFu) return NOR_SIN_PROTECCION;
	const uint8_t s2 = estado(O_ESTADO2), s3 = estado(O_ESTADO3), s1 = estado(O_ESTADO) & 0xFCu;
	if (s2 & 0x41u || s3 & 0x04u) return NOR_SIN_PROTECCION;             /* SRL, CMP o WPS: no es lo esperado */
	if (s1 != 0 && s1 != PROT_CAL && s1 != 0x64u) return NOR_SIN_PROTECCION;    /* otra protección, o SRP */
	static const uint8_t cero = 0;
	const uint32_t d = DIR_MARCA + GU_SECTOR - 1u;
	uint8_t q = 0;
	if (!pon_estado(PROT_PRUEBA) || estado(O_ESTADO2) != s2) { (void)pon_estado(0); return NOR_SIN_PROTECCION; }
	(void)programa(d, &cero, 1);
	const int bloquea = lee(d, &q, 1) && q == 0xFF;
	if (!bloquea) {                                                      /* la ha escrito: se deshace */
		(void)pon_estado(0);
		if (borra_sector(DIR_MARCA) && con_marca) (void)programa(DIR_MARCA, marca, sizeof marca);
		return NOR_SIN_PROTECCION;
	}
	if (!pon_estado(PROT_CAL) || estado(O_ESTADO2) != s2 || estado(O_ESTADO3) != s3) { (void)pon_estado(0); return NOR_SIN_PROTECCION; }
	return NOR_BIEN;
}
nor_estado_t nor_inicio(const nor_bus_t *bus, int puede)
{
	b = bus; id = 0; abierta = datos = 0;
	b->cs(0);
	b->espera_us(200);
	/* si la radio se reinició a mitad de un borrado, el chip sigue en ello y no contesta al identificador */
	const int l = libre(500);
	id = l ? identifica() : 0;
	if (!hay(id)) { orden(O_DESPIERTA); b->espera_us(50); if (!libre(1000)) return estado(O_ESTADO) == 0xFF ? NOR_AUSENTE : NOR_OCUPADA; id = identifica(); }
	if (!hay(id)) return NOR_AUSENTE;
	if ((id & 0xFFu) != 0x16u) return NOR_OTRO_TAMANO;  /* 4 MB justos: con otro tamaño nuestra zona no es la que creemos */
	/* primero, sin escribir, si la zona es nuestra o está sin estrenar; luego la calibración protegida por el chip, y solo
	 * entonces, si hace falta, la marca. Con la batería baja no se escribe nada, ni la prueba de la protección */
	nor_estado_t e = estrena(DIR_MARCA, marca, GU_BASE, DIR_MARCA, 0);
	if (e != NOR_BIEN && e != NOR_NO_ESCRIBE) return e;
	if (!puede) return NOR_NO_ESCRIBE;
	const int con_marca = e == NOR_BIEN;
	if ((e = protege(con_marca)) != NOR_BIEN) return e;
	if (!con_marca) e = programa(DIR_MARCA, marca, sizeof marca) ? NOR_BIEN : NOR_NO_ESCRIBE;   /* ya mirada en blanco arriba */
	abierta = e == NOR_BIEN;
	return e;
}
nor_estado_t nor_datos(int puede)
{
	if (!abierta) return NOR_NO_ESCRIBE;
	const nor_estado_t e = estrena(GU_DATOS, marca_d, GU_DATOS + GU_SECTOR, GU_DATOS_FIN, puede);
	datos = e == NOR_BIEN;
	return e;
}
const char *nor_motivo(nor_estado_t e)
{
	static const char *const t[] = { 0, "NOT SAVING: FLASH BUSY", "NOT SAVING: NO FLASH", "NOT SAVING: FLASH SIZE", "NOT SAVING: WRITE FAILED", "NOT SAVING: FLASH IN USE", "NOT SAVING: NO PROTECTION" };
	return t[e];
}
