/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "lineal.h"
#include "silen.h"
#include "sonido.h"

/* Escalones de 0x13 del más sordo al más sensible, con lo que atenúa cada uno (tabla de WAVE-X+; cuadra con el manual de
 * Beken: LNA corto 0/−11/−16/−19, LNA 0 a −24, mezclador 0 a −8, PGA 0 a −33 dB) */
static const struct { uint16_t w; int8_t db; } paso[] = {
	{0x000,-93},{0x008,-91},{0x010,-88},{0x001,-87},{0x009,-85},{0x011,-82},{0x002,-81},{0x00A,-79},{0x012,-76},
	{0x003,-75},{0x00B,-73},{0x013,-70},{0x004,-69},{0x00C,-67},{0x00D,-64},{0x01C,-61},{0x01D,-58},{0x01E,-55},
	{0x01F,-52},{0x03E,-50},{0x03F,-47},{0x05E,-45},{0x05F,-42},{0x07E,-40},{0x07F,-37},{0x09F,-34},{0x0BF,-32},
	{0x0DF,-30},{0x0FF,-28},{0x1DF,-26},{0x1FF,-24},{0x2BF,-23},{0x2DF,-21},{0x2FF,-19},{0x35E,-17},{0x35F,-14},
	{0x37E,-12},{0x37F,-9},{0x38F,-6},{0x3BF,-4},{0x3DF,-2},{0x3FF,0},
};
const int lineal_pasos = (int)(sizeof paso / sizeof paso[0]);
#define TOPE (lineal_pasos - 1)
#define GANANCIA_FM (-7)        /* 0x13 = 0x03BE, el de la FM: así el nivel es comparable entre modos */
#define NIVEL 142               /* 0x67 al que se lleva la señal: por encima, la AM se deforma */
uint16_t lineal_palabra(int i) { return paso[i < 0 ? 0 : i > TOPE ? TOPE : i].w; }
int lineal_db(int i) { return paso[i < 0 ? 0 : i > TOPE ? TOPE : i].db; }

/* 0x43: bits 14-12 el filtro de RF, 8-6 el de audio, 5-4 el canal. 1,7 · 2,5 · 3,0 kHz, y 2,5 kHz con canal de 6,25 */
enum { F17 = 0x0048, F25 = 0x2048, F30 = 0x3048, F25E = 0x2058 };

bool lineal_de(modo_t m, uint32_t hz, const ajustes_t *a, lineal_t *l)
{
	const int ssb = a->son.ssb;             /* menú: 0,5 · 1 · 1,2 · 2,2 · 3 · 4 kHz; el chip no baja de 1,7 */
	l->r47 = 0x6540; l->fi_cero = true;
	switch (m) {
	case M_AM: l->lo_hz = hz; l->r47 = 0x6740; l->fi_cero = false; l->r43 = a->son.am_aire ? F25E : F30; return true;
	case M_USB: l->lo_hz = hz + LINEAL_BFO; l->r43 = ssb <= 3 ? F17 : ssb == 4 ? F25 : F30; return true;
	case M_LSB: l->lo_hz = hz - LINEAL_BFO; l->r43 = ssb <= 3 ? F17 : ssb == 4 ? F25 : F30; return true;
	/* por debajo del dial lo que mide la nota: una estación en el dial suena a «CW pitch» */
	case M_CW: l->lo_hz = (uint32_t)((int32_t)hz - sonido_nota_hz(a->son.cw_tono) - a->son.cw_desp * 50); l->r43 = F17; return true;
	default: return false;
	}
}

void lineal_empieza(lineal_rx_t *r)
{
	*r = (lineal_rx_t){ .i = (int8_t)TOPE, .callado = 8 };         /* 160 ms: sin el golpe de ruido en cada paso del dial */
}

static void ganancia(lineal_rx_t *r, bool ssb, unsigned bruto)
{
	/* en banda lateral no hay portadora: una pausa no puede subir la ganancia, o el ruido «respira» entre palabras */
	const unsigned espera = ssb ? 75 : 30, lento = ssb ? 4 : 2;
	const unsigned media = r->antes ? (bruto + r->antes) / 2 : bruto;
	r->antes = (uint16_t)bruto;
	const int db = ((int)media - NIVEL) / 2;
	if (db >= 10) {                         /* muy fuerte: de golpe */
		const int quiere = paso[r->i].db - (db - 8);
		while (r->i > 0 && paso[r->i].db > quiere) r->i--;
		r->espera = 30;
	} else if (db >= 1) { if (r->i > 0) r->i--; r->espera = (uint16_t)espera; }
	else if (db >= -6) r->espera = (uint16_t)espera;
	else if (r->espera) r->espera--;
	else if (r->i < TOPE && ++r->lento >= lento) { r->lento = 0; r->i++; }
}

bool lineal_lee(lineal_rx_t *r, bool ssb, int sql, unsigned bruto, int ruido, int *dbm)
{
	bruto &= 0x1FFu;
	if (sql < 0) sql = 0;
	if (sql > 9) sql = 9;
	const int n = *dbm = (int)bruto / 2 - 160 - (paso[r->i].db - GANANCIA_FM);
	ganancia(r, ssb, bruto);
	if (r->callado) { r->callado--; return false; }
	bool quiere;
	if (!ssb) {                             /* AM: por el ruido, como WAVE-X+: 7 más de margen que la FM, y 10 para seguir abierto. Topes: el vacío sin antena marca de 55 a 66 */
		const int u = silen_umbral(sql) + 7, cierra = u + 10;
		quiere = !sql || ruido < (r->abierto ? (cierra > 58 ? 58 : cierra) : (u > 54 ? 54 : u));
	} else {                                /* sin portadora: por el nivel sobre el canal vacío, que se aprende cerrado */
		if (!r->abierto) {
			if (!r->suelo || n < r->suelo) { r->suelo = (int16_t)n; r->suelo_t = 0; }
			else if (++r->suelo_t >= 2000 / LINEAL_MS) { r->suelo_t = 0; r->suelo++; }
		}
		quiere = !sql || n >= r->suelo + 3 + sql;
	}
	if (quiere || !r->abierto) r->cola_ms = 0;
	else if ((r->cola_ms = (uint16_t)(r->cola_ms + LINEAL_MS)) < (ssb ? 1000 : 320)) quiere = true;      /* las pausas de la voz y los huecos de la telegrafía */
	/* AM: la portadora se ha ido. Ganancia entera otra vez, o el nivel del canal vacío saldría falso (WAVE-X+, #212) */
	if (r->abierto && !quiere && !ssb) { r->i = (int8_t)TOPE; r->antes = 0; r->espera = 0; }
	r->abierto = quiere;
	return quiere;
}
