/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "ecual.h"

/* Estante de primer orden por la transformada bilineal, con k = tan(pi f / 8000) en 1/4096 y G la ganancia:
 *   graves  (1 + G k) + (G k - 1) z^-1          agudos  (G + k) + (k - G) z^-1
 *           -------------------------                   -----------------------
 *           (1 + k) + (k - 1) z^-1                      (1 + k) + (k - 1) z^-1
 * Para bajar, la misma fracción al revés. */
static void tramo(ecual_tramo_t *t, int db, int32_t k, int agudos)
{
	static const uint16_t gan[4] = { 5786, 8173, 11544, 16306 };    /* 10^(dB/20) en 1/4096: 3, 6, 9 y 12 dB */
	int paso = (db < 0 ? -db : db);
	paso = paso > 13 ? 4 : (paso + 1) / 3;
	t->b0 = t->b1 = t->a1 = t->x1 = t->y1 = 0;
	if (!paso) return;
	const int32_t g = gan[paso - 1], u = 4096;
	int32_t n0 = agudos ? g + k : u + g * k / u, n1 = agudos ? k - g : g * k / u - u, d0 = u + k, d1 = k - u;
	if (db < 0) { int32_t x = n0; n0 = d0; d0 = x; x = n1; n1 = d1; d1 = x; }
	t->b0 = n0 * 16384 / d0; t->b1 = n1 * 16384 / d0; t->a1 = d1 * 16384 / d0;
}
void ecual_pon(ecual_t *e, int graves_db, int agudos_db) { tramo(&e->g, graves_db, 403, 0); tramo(&e->a, agudos_db, 4096, 1); }

static int32_t pasa(ecual_tramo_t *t, int32_t v)
{
	if (!t->b0) return v;
	int64_t y = ((int64_t)t->b0 * v + (int64_t)t->b1 * t->x1 - (int64_t)t->a1 * t->y1) / 16384;
	if (y > (1 << 29)) y = 1 << 29; else if (y < -(1 << 29)) y = -(1 << 29);
	t->x1 = v; t->y1 = (int32_t)y;
	return (int32_t)y;
}
void ecual(ecual_t *e, int16_t *x, int n)
{
	if (!e->g.b0 && !e->a.b0) return;
	for (int i = 0; i < n; i++) {
		const int32_t s = (pasa(&e->a, pasa(&e->g, x[i] * 256)) + 128) >> 8;    /* 8 bits de más: lo flojo no se pierde */
		x[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
	}
}
