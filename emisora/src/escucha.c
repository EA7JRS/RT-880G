/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "escucha.h"
#include <string.h>
#include "bandas.h"
/* Los tiempos son los de la guardia de WAVE-X+; hay que medirlos con esta radio */
#define VISTAZO 60u             /* ms buscando portadora */
#define ENTRE 130u              /* ms en lo principal entre dos vistazos */
#define VENTANA 10000u
const sintonia_t gu_sint[N_GUARDIAS] = { { 156800000u, M_FM, DEC_NADA, 0, 0, 0 }, { 156525000u, M_FM, DEC_DSC, 1, 0, 0 }, { 406031000u, M_FM, DEC_406, 1, 0, 0 }, { 162400000u, M_FM, DEC_SAME, 1, 0, 0 } };
const uint32_t noaa_hz[7] = { 162400000u, 162425000u, 162450000u, 162475000u, 162500000u, 162525000u, 162550000u };

static int siguiente(escucha_t *e, int mask)     /* a cuál le toca, o -1 */
{
	for (int k = 0; k < N_GUARDIAS; k++) {
		const int g = (e->turno + k) % N_GUARDIAS;
		if (!(mask >> g & 1) || e->seco[g]) continue;
		if (g == GU_SAME && e->same_ms < 5000 && !e->midiendo) continue;
		e->turno = (uint8_t)((g + 1) % N_GUARDIAS);
		return g;
	}
	return -1;
}
static void vuelve(escucha_t *e, int g, uint32_t seco) { e->mira = e->dentro = 0; e->t = 0; e->seco[g] = seco; }
sintonia_t escucha_tic(escucha_t *e, const sintonia_t *base, int solo, int mask, uint32_t ms, int abierto, int leyendo, int dbm)
{
	e->mascara = (uint8_t)mask; e->solo = solo != 0;
	const uint32_t s = ms + e->ms; e->s += s / 1000; e->ms = (uint16_t)(s % 1000);
	for (int g = 0; g < N_GUARDIAS; g++) e->seco[g] = e->seco[g] > ms ? e->seco[g] - ms : 0;
	if (e->same_ms < 100000) e->same_ms += ms;
	if (e->elige_ms < 0x7FFFFFFFu) e->elige_ms += ms;
	if (e->mira) e->en_ms[e->mira - 1] += ms;
	e->vent_ms += ms;
	if (e->vent_ms >= VENTANA) {
		for (int g = 0; g < N_GUARDIAS; g++) { const uint32_t p = e->en_ms[g] * 100u / e->vent_ms; e->pct[g] = (uint8_t)(e->hay_pct ? (e->pct[g] * 2u + p + 1u) / 3u : p); e->en_ms[g] = 0; }
		e->vent_ms = 0; e->hay_pct = 1;
	}
	if (solo || !mask) { e->mira = e->dentro = 0; e->t = 0; e->ocupado = 0; return *base; }
	if (e->mira && !(mask >> (e->mira - 1) & 1)) vuelve(e, e->mira - 1, 0);
	e->t += ms;
	if (!e->mira) {
		e->ocupado = abierto != 0;
		if (abierto) e->t = 0;          /* lo principal manda */
		else if (e->t >= ENTRE) {
			const int g = siguiente(e, mask);
			e->t = 0;
			if (g >= 0) {
				e->mira = (uint8_t)(g + 1);
				if (g == GU_SAME) { e->same_ms = 0; if (!e->midiendo && (e->elige_ms >= 1800000u || !e->same_dbm[0])) { e->midiendo = 1; e->elige_ms = 0; } }
			}
		}
	} else {
		const int g = e->mira - 1;
		if (g == GU_SAME && e->midiendo) {      /* el canal más fuerte de los siete, uno por vistazo */
			if (e->t >= VISTAZO) {
				e->same_dbm[e->midiendo - 1] = (int16_t)(dbm ? dbm : -1);
				if (++e->midiendo == 8) { e->midiendo = 0; e->same_canal = 0; for (int i = 1; i < 7; i++) if (e->same_dbm[i] > e->same_dbm[e->same_canal]) e->same_canal = (uint8_t)i; }
				vuelve(e, g, 0);
			}
		} else if (g == GU_SAME) {
			if (leyendo) e->ult_s[g] = e->s + 1;
			if (leyendo ? e->t >= 20000 : e->t >= 400) vuelve(e, g, 0);
		} else if (!e->dentro) {
			if (abierto || leyendo) { e->dentro = 1; e->t = 0; }
			else if (e->t >= VISTAZO) vuelve(e, g, 0);
		} else {
			if (leyendo || (g == GU_16 && abierto)) { e->t = 0; e->ult_s[g] = e->s + 1; }
			/* el 16 se queda 3 s tras callarse; una portadora sin datos en DSC o 406 no lo retiene */
			const uint32_t tope = g == GU_16 ? 3000u : g == GU_DSC ? 1200u : 650u;
			if (e->t >= tope) vuelve(e, g, g == GU_16 ? 0 : 2000u);
		}
	}
	if (!e->mira) return *base;
	sintonia_t r = gu_sint[e->mira - 1];
	if (e->mira - 1 == GU_SAME) r.hz = noaa_hz[e->midiendo ? e->midiendo - 1 : e->same_canal];
	if (e->mira - 1 == GU_16) r.mudo = !e->dentro;
	return r;
}
guardia_estado_t escucha_estado(const escucha_t *e, int g)
{
	if (!(e->mascara >> g & 1)) return GE_OFF;
	if (e->solo) return GE_PANTALLA;
	if (e->mira == g + 1 && e->dentro) return GE_OYENDO;
	return e->ocupado || (e->mira && e->dentro) ? GE_OCUPADO : GE_GUARDIA;
}
