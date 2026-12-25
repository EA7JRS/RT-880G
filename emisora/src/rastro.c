/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "rastro.h"
#include "geo.h"
#include "gps.h"
void rastro_tic(rastro_t *r)
{
	int32_t la, lo;
	if (!r->sep_m) r->sep_m = 25;
	if (!gps.fix || !gps_good() || !gps_best(&la, &lo)) return;
	if (r->n) {
		const uint32_t m = geo_metres_e5(r->p[r->n - 1].la, r->p[r->n - 1].lo, la, lo);
		if (m < r->sep_m) return;
		if (m > 100000u) r->n = 0;              /* encendida en otro sitio */
	}
	if (r->n == N_RASTRO) { for (int i = 0; i < N_RASTRO / 2; i++) r->p[i] = r->p[2 * i + 1]; r->n = N_RASTRO / 2; r->sep_m *= 2; }
	r->p[r->n].la = la; r->p[r->n++].lo = lo;
}
