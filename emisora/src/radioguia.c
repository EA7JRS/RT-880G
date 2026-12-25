/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "radioguia.h"
#include "geo.h"
int vor_cerca(int32_t la, int32_t lo, uint8_t *ix, int max)
{
	uint32_t d[8];
	int n = 0;
	if (max > 8) max = 8;
	for (int i = 0; i < n_vor_lista; i++) {
		const uint32_t m = geo_metres_e5(la, lo, vor_lista[i].lat, vor_lista[i].lon);
		if (n == max && m >= d[n - 1]) continue;
		int k = n < max ? n++ : n - 1;
		while (k && d[k - 1] > m) { d[k] = d[k - 1]; ix[k] = ix[k - 1]; k--; }
		d[k] = m; ix[k] = (uint8_t)i;
	}
	return n;
}
int vor_radial_gps(const vor_est_t *e, int32_t la, int32_t lo, double anno)
{
	const double g = geo_bearing(e->lat / 1e5, e->lon / 1e5, la / 1e5, lo / 1e5) - wmm_declination(e->lat / 1e5, e->lon / 1e5, 0.3, anno);
	int r = (int)(g * 10 + 3600.5) % 3600;
	return r;
}
