/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "teclas.h"
#include <string.h>

#define REBOTE_MS 20u
#define LARGA_MS 600u
#define NINGUNA (-1)
#define VARIAS (-2)             /* hasta que se suelten todas */

void teclas_inicio(teclas_t *t) { memset(t, 0, sizeof *t); t->tecla = VARIAS; }         /* lo que ya estuviera apretado al encender no cuenta */

pulsa_t teclas_lee(teclas_t *t, uint32_t ap, uint32_t ms)
{
	const pulsa_t nada = { 0, G_NADA };
	if (ms > 1000u) ms = 1000u;
	ap &= (1u << N_TECLAS) - 1u;
	if (ap != t->cruda) { t->cruda = ap; t->quieta_ms = 0; }
	else if (t->quieta_ms < REBOTE_MS) t->quieta_ms = (uint16_t)(t->quieta_ms + ms);
	if (t->quieta_ms >= REBOTE_MS) t->firme = t->cruda;
	const uint32_t f = t->firme;
	if (!f) {
		if (t->tecla == VARIAS && (t->cruda || t->quieta_ms < REBOTE_MS)) return nada;
		const int k = t->tecla;
		t->tecla = NINGUNA;
		if (k >= 0 && !t->larga && k != T_SUBE && k != T_BAJA) return (pulsa_t){ (uint8_t)k, G_CORTA };
		return nada;
	}
	if (f & (f - 1u)) { t->tecla = VARIAS; return nada; }
	if (t->tecla == VARIAS) return nada;
	int k = 0;
	while (!(f >> k & 1u)) k++;
	const int rep = k == T_SUBE || k == T_BAJA;
	if (t->tecla != k) {
		if (t->tecla >= 0) { t->tecla = VARIAS; return nada; }          /* de una a otra sin soltar */
		t->tecla = (int8_t)k; t->dura_ms = 0; t->larga = 0; t->prox_ms = 400;
		return rep ? (pulsa_t){ (uint8_t)k, G_PASO } : nada;
	}
	if (rep && t->dura_ms >= 50000u) { t->dura_ms = (uint16_t)(t->dura_ms - 40000u); t->prox_ms = (uint16_t)(t->prox_ms - 40000u); }        /* sin fin */
	if (t->dura_ms < 60000u) t->dura_ms = (uint16_t)(t->dura_ms + ms);
	if (rep && !t->larga && t->dura_ms >= LARGA_MS) { t->larga = 1; return (pulsa_t){ (uint8_t)k, G_LARGA }; }     /* mantenida: la escucha (SCAN) */
	if (rep) {
		if (t->dura_ms < t->prox_ms) return nada;
		t->prox_ms = (uint16_t)(t->dura_ms + (t->dura_ms < 1500u ? 120u : t->dura_ms < 4000u ? 60u : 30u));
		return (pulsa_t){ (uint8_t)k, G_PASO };
	}
	if (!t->larga && t->dura_ms >= LARGA_MS) { t->larga = 1; return (pulsa_t){ (uint8_t)k, G_LARGA }; }
	return nada;
}
