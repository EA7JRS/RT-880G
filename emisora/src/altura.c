/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "altura.h"
#include <string.h>
#include "gps.h"
void altura_inicio(altura_t *a) { memset(a, 0, sizeof *a); a->max = a->min = ALT_NADA; }
void altura_tic(altura_t *a, uint32_t ms)
{
	if (ms > 10000u) ms = 10000u;
	a->ms = (uint16_t)(a->ms + ms);
	if (gps.fix && gps.alt_ok && a->k < 200) { a->suma += gps.alt_dm / 5; a->k++; }
	if (a->ms < 10000u) return;
	a->ms = (uint16_t)(a->ms - 10000u);
	if (a->n == N_ALT) { memmove(a->v, a->v + 1, sizeof a->v[0] * (N_ALT - 1)); a->n--; }
	const int32_t m = a->k ? a->suma / a->k : ALT_NADA;
	const int16_t v = (int16_t)(m > 32767 ? 32767 : m < -32767 && a->k ? -32767 : m);
	a->v[a->n++] = v;
	if (a->k) {
		if (a->max == ALT_NADA || v > a->max) a->max = v;
		if (a->min == ALT_NADA || v < a->min) a->min = v;
	}
	a->suma = 0; a->k = 0;
}
int altura_ritmo(const altura_t *a, int *r)
{
	if (a->n < 4 || a->v[a->n - 1] == ALT_NADA || a->v[a->n - 4] == ALT_NADA) return 0;
	*r = a->v[a->n - 1] - a->v[a->n - 4];   /* medios metros en 30 s = metros por minuto */
	return 1;
}
