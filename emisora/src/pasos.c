/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "pasos.h"
#include <string.h>
#include "gps.h"
double pasos_jd(void) { return gps.have_time && gps.tod_ok ? jd_of(2000 + gps.year, gps.month, gps.day, gps.hour, gps.minute, gps.second) : 0; }
static int clase(int i, double jd) { const pass_t *p = &passes[i]; return p->state != 2 || p->set_jd <= jd ? p->state == 3 ? 3 : 2 : p->rise_jd <= jd ? 0 : 1; }
int pasos_orden(uint8_t *ix, double jd)
{
	const int n = nsats;
	for (int i = 0; i < n; i++) {
		int k = i;
		const int c = clase(i, jd);
		for (; k; k--) {
			const int o = ix[k - 1], co = clase(o, jd);
			if (co < c || (co == c && (c > 1 || passes[o].rise_jd <= passes[i].rise_jd))) break;
			ix[k] = ix[k - 1];
		}
		ix[k] = (uint8_t)i;
	}
	return n;
}
void pasos_sigue(pasos_t *p, int c) { if (p->cual == c && p->base != 0) return; memset(p, 0, sizeof *p); p->cual = (uint8_t)c; p->ms = 1000; }
static uint32_t cerca(uint32_t puesto, uint32_t f) { return puesto && (puesto > f ? puesto - f : f - puesto) < SAT_SALTO ? puesto : f; }
void pasos_tic(pasos_t *p, uint32_t ms, int32_t la, int32_t lo)
{
	const double jd = pasos_jd(), a = la / 1e5, o = lo / 1e5;
	if (jd == 0 || !nsats) { p->hay = 0; return; }
	sats_step(jd, a, o, 1);
	if (p->cual >= nsats) { p->hay = 0; return; }
	const pass_t *q = &passes[p->cual];
	p->ms = (uint16_t)(p->ms + (ms > 5000 ? 5000 : ms));
	if (p->ms >= 1000) {
		p->ms = 0;
		look(&sats[p->cual], jd, a, o, 0.05, &p->ahora); p->hay = 1;
		const satdef_t *d = &satdefs[p->cual];
		p->bajada = d->down ? cerca(p->bajada, doppler(d->down, p->ahora.rate_kms, 0) + (uint32_t)(int32_t)p->ajuste_hz) : 0;
		p->subida = d->up ? cerca(p->subida, doppler(d->up, p->ahora.rate_kms, 1)) : 0;
	} else if (q->state == 2 && (p->base != q->rise_jd || p->n_camino < N_CAMINO)) {
		look_t x;
		if (p->base != q->rise_jd) { p->base = q->rise_jd; p->n_camino = 0; }
		look(&sats[p->cual], q->rise_jd + (q->set_jd - q->rise_jd) * p->n_camino / (N_CAMINO - 1), a, o, 0.05, &x);
		p->caz[p->n_camino] = (int16_t)(x.az + .5); p->cel[p->n_camino++] = (int8_t)(x.el < 0 ? 0 : x.el + .5);
	}
}
