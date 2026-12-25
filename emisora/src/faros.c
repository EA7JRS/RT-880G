/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "faros.h"
#include <string.h>
#include "geo.h"

#define DIR (GU_DATOS + GU_SECTOR)
#define CAB 20u
#define IND 402u
#define POR 16u
static const flash_t *fl;
static uint16_t cuantos;
static uint32_t fecha, suma;
static struct { uint8_t cab[CAB], sector, p; uint32_t crc; } ca;        /* sector: el de la última parte buena, más 1 */

static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static int cabecera(const uint8_t *c) { return !memcmp(c, "VORS", 4) && u16(c + 4) == 1 && u16(c + 6) && u32(c + 16) == guarda_crc(0, c, 16); }
int faros_inicio(const flash_t *f)
{
	uint8_t b[64];
	fl = f; cuantos = 0; fecha = suma = 0;
	if (!f->lee(DIR, b, CAB) || !cabecera(b)) return 0;
	const uint16_t n = u16(b + 6);
	const uint32_t cr = u32(b + 12), fe = u32(b + 8), largo = IND + POR * n;
	if (largo > GU_DATOS_FIN - DIR - CAB) return 0;
	uint32_t s = 0, d = DIR + CAB;
	for (uint32_t q = largo; q;) { const uint32_t k = q < sizeof b ? q : (uint32_t)sizeof b; if (!f->lee(d, b, k)) return 0; s = guarda_crc(s, b, k); d += k; q -= k; }
	if (s != cr) return 0;
	cuantos = n; fecha = fe; suma = cr;
	return n;
}
int faros_cuantos(void) { return cuantos; }
uint32_t faros_fecha(void) { return fecha; }
uint32_t faros_crc(void) { return suma; }
int faros_busca(uint32_t hz, const char *id, int hay, int32_t la, int32_t lo, faro_t *q)
{
	static const char letra[33] = "\0ABCDEFGHIJKLMNOPQRSTUVWXYZ -/.'";
	uint8_t b[POR];
	uint32_t k = 0, mejor = 0xFFFFFFFFu;
	memset(q, 0, sizeof *q);
	if (!cuantos || hz < 108000000u || hz > 117975000u) return 0;
	const uint32_t canal = (hz - 108000000u + 25000u) / 50000u;    /* el más cercano: se puede oír sintonizado al lado */
	if (canal >= 200u) return 0;
	int n = 0;
	for (; id[n]; n++) { if (n == 3 || id[n] < 'A' || id[n] > 'Z') return 0; k = k * 27u + (uint32_t)(id[n] - '@'); }
	if (n < 2) return 0;
	if (n == 2) k *= 27u;
	if (!fl->lee(DIR + CAB + 2u * canal, b, 4)) return 0;
	const uint32_t de = u16(b), a = u16(b + 2);
	if (a > cuantos) return 0;
	for (uint32_t i = de; i < a; i++) {
		if (!fl->lee(DIR + CAB + IND + POR * i, b, POR)) return 0;
		const uint32_t w0 = u32(b), w1 = u32(b + 4), w2 = u32(b + 8);
		if ((w0 & 0x7FFFu) != k) continue;
		const int32_t y = ((int32_t)((w0 >> 15 | w1 << 17) & 0x1FFFFFu) - 900000) * 10, x = ((int32_t)(w1 >> 4 & 0x3FFFFFu) - 1800000) * 10;
		const uint32_t m = hay ? geo_metres_e5(la, lo, y, x) : 0;
		if (m >= mejor || (hay && m > FARO_LEJOS)) continue;
		mejor = m;
		q->hay = 1; q->lat = y; q->lon = x;
		const int v = (int)((w1 >> 26 | w2 << 6) & 1023u);
		q->decl10 = v == 1023 ? FARO_SIN : (int16_t)(v - 512);
		uint64_t s = (uint64_t)u32(b + 12) << 28 | w2 >> 4;
		for (int j = 0; j < 12; j++, s >>= 5) q->nombre[j] = letra[s & 31u];
		q->nombre[12] = 0;
	}
	return q->hay;
}
int faro_radial(const faro_t *q, int32_t la, int32_t lo, double anno)
{
	const double d = q->decl10 == FARO_SIN ? wmm_declination(q->lat / 1e5, q->lon / 1e5, 0.3, anno) : q->decl10 / 10.;
	const double g = geo_bearing(q->lat / 1e5, q->lon / 1e5, la / 1e5, lo / 1e5) - d;
	return (int)(g * 10 + 7200.5) % 3600;
}
int faros_parte(const flash_t *f, int sector, int p, const uint8_t *b)
{
	const uint32_t d = DIR + GU_SECTOR * (uint32_t)sector + 1024u * (uint32_t)p;
	if (sector < 0 || d >= GU_DATOS_FIN || p < 0 || p > 3) return 0;
	const uint32_t cr = guarda_crc(0, b, 1024);
	if (ca.sector == sector + 1 && ca.p == p && ca.crc == cr) return 1;     /* otra vez la misma: se perdió nuestra respuesta */
	const int sigue = p ? ca.sector == sector + 1 && ca.p == p - 1 : sector || cabecera(b);
	ca.sector = 0; cuantos = 0;
	if (!sigue || (!p && !f->borra(d))) return 0;
	for (uint32_t i = 0; i < 1024; i += 256) {
		const uint32_t q = !sector && !p && !i ? CAB : 0;       /* la cabecera, lo último de todo */
		if (q) memcpy(ca.cab, b, CAB);
		if (!f->escribe(d + i + q, b + i + q, 256u - q)) return 0;
	}
	if (!sector && p == 3 && (!f->escribe(DIR, ca.cab, CAB) || !faros_inicio(f))) return 0;
	ca.sector = (uint8_t)(sector + 1); ca.p = (uint8_t)p; ca.crc = cr;
	return 1;
}
