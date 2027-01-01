/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "lineal.h"
#include "silen.h"
#include "sonido.h"

/* Escalones de 0x13 del más sordo al más sensible, con los dB que quita cada uno. Lo que quita cada etapa de este chip, al
 * dB (sale exacto de los 96 escalones que usa la 1.16): LNA corto 0/−24/−30/−33, LNA 0/−2/−4/−6/−9/−14/−19/−24, mezclador
 * 0/−3/−6/−8, PGA 0/−3/−6/−9/−15/−21/−27/−33. Hasta la 0.0.5 iba la tabla de WAVE-X+, que se equivocaba hasta en 6 dB. Hasta
 * −30 dB el LNA corto va entero: es la primera etapa, y bajarla con una señal floja la hunde en el ruido */
static const struct { uint16_t w; int8_t db; } paso[] = {
	{0x000,-98},{0x010,-93},{0x009,-90},{0x021,-87},{0x00A,-84},{0x022,-81},{0x00B,-78},{0x023,-75},{0x01B,-72},
	{0x06A,-69},{0x072,-66},{0x06B,-63},{0x26A,-60},{0x23B,-58},{0x253,-56},{0x26B,-54},{0x245,-52},{0x254,-50},
	{0x26C,-48},{0x2B3,-46},{0x285,-44},{0x294,-42},{0x2B4,-40},{0x2D4,-38},{0x29D,-36},{0x2B6,-34},{0x2D6,-32},
	{0x36B,-30},{0x345,-28},{0x354,-26},{0x36C,-24},{0x3B3,-22},{0x385,-20},{0x394,-18},{0x3B4,-16},{0x3D4,-14},
	{0x39D,-12},{0x3B6,-10},{0x3D6,-8},{0x3F6,-6},{0x3BF,-4},{0x3DF,-2},{0x3FF,0},
};
const int lineal_pasos = (int)(sizeof paso / sizeof paso[0]);
#define TOPE (lineal_pasos - 1)
#define GANANCIA_FM (-7)        /* 0x13 = 0x03BE, el de la FM: así el nivel es comparable entre modos */
#define NIVEL 142               /* 0x67 al que se lleva la señal: por encima, la AM se deforma */
uint16_t lineal_palabra(int i) { return paso[i < 0 ? 0 : i > TOPE ? TOPE : i].w; }
int lineal_db(int i) { return paso[i < 0 ? 0 : i > TOPE ? TOPE : i].db; }

/* 0x43: bits 14-12 el filtro de RF, 8-6 el de audio, 5-4 el canal. 1,7 · 2,5 · 3,0 kHz, y 2,5 kHz con canal de 6,25 */
enum { F17 = 0x0048, F25 = 0x2048, F30 = 0x3048, F25E = 0x2058, FM25 = 0x3028 };      /* FM25: el de bk_receive() */

const receta_t lineal_receta[] = {
	{ F30,  0x6740, 0xB3A8, 0xB02E, 0xC100, 0x2AAB, true },         /* 1: la de Wide */
	{ FM25, 0x6740, 0xB32C, 0x302E, 0xC000, 0x2AAB, true },         /* 2: la 1.16, también con su volumen */
	{ F30,  0x6740, 0xBBBF, 0xB02E, 0xC000, 0x2AAB, true },         /* 3: el DM-32 con WAVE-X+, con su volumen */
	{ F30,  0x6740, 0xB3FF, 0xB02E, 0xC100, 0x2AAB, true },         /* 4: la de Wide con el audio al máximo */
	{ F30,  0x6740, 0xB3FF, 0x302E, 0xC100, 0x2AAB, false },        /* 5: al máximo, ganancia del chip en marcha y sin AFC */
	{ F30,  0x6540, 0xB3FF, 0xB02E, 0xC100, 0,      false },        /* 6: banda base al máximo: la portadora, como un silbido */
	{ FM25, 0x6140, 0xB3A8, 0xB02E, 0xC000, 0x2AAB, true },         /* 7: la FM, que suena: para comparar */
};
const int lineal_recetas = (int)(sizeof lineal_receta / sizeof lineal_receta[0]);

bool lineal_de(modo_t m, uint32_t hz, const ajustes_t *a, lineal_t *l)
{
	const int ssb = a->son.ssb;             /* menú: 0,5 · 1 · 1,2 · 2,2 · 3 · 4 kHz; el chip no baja de 1,7 */
	l->r47 = 0x6540; l->fi_cero = true; l->de_fabrica = false; l->prueba = false;
	switch (m) {
	/* AM filter = Factory: lo que escribe la 1.16 en 126,4 MHz AM (análisis de uv98, research/radio018): 0x43 se queda en
	 * el de la FM de 25 kHz, y no toca 0x7E. Para comparar en la radio con nuestra receta, que es la de WAVE-X+ */
	case M_AM: l->lo_hz = hz; l->r47 = 0x6740; l->fi_cero = false; l->de_fabrica = a->son.am_aire == 2; l->prueba = a->son.am_aire == 3;
		l->r43 = l->de_fabrica ? FM25 : a->son.am_aire == 1 ? F25E : F30; return true;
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
