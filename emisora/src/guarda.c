/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "guarda.h"
#include <string.h>

#define MARCA 0x47383830u       /* "088G" */
typedef struct { uint32_t marca, orden; uint16_t largo; uint8_t tipo, version; uint32_t crc, crc_cab; } cab_t;
_Static_assert(sizeof(cab_t) == GU_CABECERA, "cabecera");

const anillo_t gu_ajustes = { GU_BASE, 8, 1, 1, 512 };                  /* 64 guardados por vuelta (registro de 512 B; el anillo sigue en sus 8 sectores) */
const anillo_t gu_vfo = { GU_BASE + 0x8000u, 4, 2, 1, 2048 };           /* 8 */
const anillo_t gu_mensajes = { GU_BASE + 0xC000u, 8, 3, 1, 4096 };      /* 8 */

const anillo_t gu_satelites = { GU_BASE + 0x14000u, 3, 4, 1, 2048 };   /* 6; tres sectores: con uno gastado, sigue */

uint32_t guarda_crc(uint32_t c, const void *b, uint32_t n)
{
	const uint8_t *p = b;
	c = ~c;
	while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u))); }
	return ~c;
}
static int nuestra(uint32_t d, uint32_t n) { return d >= GU_BASE && d < GU_FIN && n <= GU_FIN - d; }
static uint32_t huecos(const anillo_t *a) { return a->sectores * GU_SECTOR / a->hueco; }
static int cabecera(const flash_t *f, const anillo_t *a, uint32_t i, cab_t *c)
{
	return f->lee(a->base + i * a->hueco, c, sizeof *c) && c->marca == MARCA && c->tipo == a->tipo && c->crc_cab == guarda_crc(0, c, sizeof *c - 4) && c->largo <= a->hueco - sizeof *c;
}
static int entero(const flash_t *f, const anillo_t *a, uint32_t i, const cab_t *c)
{
	uint8_t b[64];
	uint32_t s = 0, d = a->base + i * a->hueco + sizeof *c;
	for (uint32_t q = c->largo; q;) { const uint32_t k = q < sizeof b ? q : (uint32_t)sizeof b; if (!f->lee(d, b, k)) return 0; s = guarda_crc(s, b, k); d += k; q -= k; }
	return s == c->crc;
}
/* El último registro entero; antes: solo los de orden menor que ese (0: cualquiera). -1 ninguno */
static int ultimo(const flash_t *f, const anillo_t *a, cab_t *c)
{
	uint32_t tope = 0; int con_tope = 0;
	for (;;) {
		int m = -1; cab_t x;
		for (uint32_t i = 0; i < huecos(a); i++) if (cabecera(f, a, i, &x) && (!con_tope || (int32_t)(x.orden - tope) < 0) && (m < 0 || (int32_t)(x.orden - c->orden) > 0)) { m = (int)i; *c = x; }
		if (m < 0 || entero(f, a, (uint32_t)m, c)) return m;
		tope = c->orden; con_tope = 1;          /* a medio escribir: el anterior */
	}
}
uint32_t guarda_donde(const flash_t *f, const anillo_t *a, int *n)
{
	cab_t c;
	const int i = ultimo(f, a, &c);
	if (i < 0 || c.version != a->version) return 0;
	*n = c.largo;
	return a->base + (uint32_t)i * a->hueco + (uint32_t)sizeof c;
}
int guarda_lee(const flash_t *f, const anillo_t *a, void *b, int n)
{
	int hay;
	const uint32_t d = guarda_donde(f, a, &hay);
	return d && hay == n && f->lee(d, b, (uint32_t)n);
}
static int limpio(const flash_t *f, uint32_t d, uint32_t n)
{
	uint8_t b[64];
	while (n) { const uint32_t k = n < sizeof b ? n : (uint32_t)sizeof b; if (!f->lee(d, b, k)) return 0; for (uint32_t i = 0; i < k; i++) if (b[i] != 0xFF) return 0; d += k; n -= k; }
	return 1;
}
static int trozos(const flash_t *f, uint32_t d, const void *b, uint32_t n)      /* por páginas de 256 */
{
	const uint8_t *p = b;
	while (n) {
		uint32_t k = 256u - (d & 255u);
		if (k > n) k = n;
		if (!nuestra(d, k) || !f->escribe(d, p, k)) return 0;
		d += k; p += k; n -= k;
	}
	return 1;
}
int guarda_pon(const flash_t *f, const anillo_t *a, const void *b, int n)
{
	cab_t c, x;
	if (n <= 0 || n > a->hueco - (int)sizeof c || !nuestra(a->base, a->sectores * GU_SECTOR)) return 0;
	const int u = ultimo(f, a, &x);
	const uint32_t total = huecos(a), por = GU_SECTOR / a->hueco;
	c = (cab_t){ MARCA, u < 0 ? 1u : x.orden + 1u, (uint16_t)n, a->tipo, a->version, guarda_crc(0, b, (uint32_t)n), 0 };
	c.crc_cab = guarda_crc(0, &c, sizeof c - 4);
	uint32_t i = u < 0 ? 0 : ((uint32_t)u + 1u) % total;
	for (uint32_t v = 0; v < total; v++, i = (i + 1u) % total) {
		const uint32_t d = a->base + i * a->hueco;
		if (u >= 0 && i / por == (uint32_t)u / por && i <= (uint32_t)u) return 0;       /* la vuelta entera sin un hueco bueno: el viejo no se toca */
		if (!limpio(f, d, a->hueco)) {
			if (i % por) continue;                  /* un guardado cortado: se deja y se sigue */
			if (!nuestra(d, GU_SECTOR) || !f->borra(d) || !limpio(f, d, a->hueco)) continue;       /* sector gastado: el siguiente */
		}
		/* primero los datos y al final la cabecera: sin ella, no existe */
		if (trozos(f, d + sizeof c, b, (uint32_t)n) && trozos(f, d, &c, sizeof c) && cabecera(f, a, i, &x) && x.orden == c.orden && entero(f, a, i, &x)) return 1;
	}
	return 0;
}
