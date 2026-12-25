/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "memoria.h"
#include <string.h>

_Static_assert(sizeof(ajustes_t) <= 256 - GU_CABECERA, "los ajustes caben en su hueco");
_Static_assert(sizeof(vfo_guardado_t) <= 2048 - GU_CABECERA, "los VFO caben en su hueco");
_Static_assert(sizeof(msj_t) <= 4096 - GU_CABECERA, "los mensajes caben en su hueco");

static vfo_guardado_t e_vfo;           /* aparte: 1 KB es mucho para la pila */
static uint32_t huella(const void *b, unsigned n) { const uint8_t *p = b; uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static uint32_t h_vfo(const mando_t *m) { return huella(m->vfo.l, sizeof m->vfo.l) ^ m->vfo.activo; }
static uint32_t h_msj(const mando_t *m) { return huella(m->aprs.msj.m, sizeof m->aprs.msj.m) ^ (uint32_t)(m->aprs.msj.n << 8 | m->aprs.msj.numero); }

void memoria_arranca(memoria_estado_t *e, mando_t *m, const flash_t *f, const memoria_t *mem, int n, uint32_t semilla)
{
	ajustes_t a;
	memset(e, 0, sizeof *e);
	const int hay = guarda_lee(f, &gu_ajustes, &a, (int)sizeof a);
	mando_inicio(m, hay ? &a : 0, mem, n, semilla);
	if (guarda_lee(f, &gu_vfo, &e_vfo, (int)sizeof e_vfo)) vfo_recupera(&m->vfo, &e_vfo);
	/* los mensajes se leen en su sitio: 3 KB menos de RAM */
	if (!guarda_lee(f, &gu_mensajes, &m->aprs.msj, (int)sizeof m->aprs.msj) || !msj_repasa(&m->aprs.msj)) msj_inicio(&m->aprs.msj, semilla);
	e->vfo = e->vfo_visto = h_vfo(m); e->msj = e->msj_visto = h_msj(m);
}
void memoria_cierra(memoria_estado_t *e, mando_t *m, const char *motivo) { e->cerrada = 1; mando_aviso(m, motivo); }
static int pon(memoria_estado_t *e, mando_t *m, const flash_t *f, const anillo_t *a, const void *b, unsigned n)
{
	if (guarda_pon(f, a, b, (int)n)) { e->fallos = 0; return 1; }
	if (++e->fallos == 3) mando_aviso(m, "SAVE FAILED");    /* tres veces seguidas: la flash no va */
	return 0;
}
int memoria_tic(memoria_estado_t *e, mando_t *m, const flash_t *f, uint32_t ms, int puede)
{
	if (m->guardar) { m->guardar = 0; e->aj_ms = 2001; }
	if (e->aj_ms > 1) e->aj_ms = e->aj_ms > ms + 1 ? e->aj_ms - ms : 1;
	e->ms += ms;
	if (e->ms >= 1000u) {
		const uint32_t v = h_vfo(m), t = h_msj(m);
		if (v != e->vfo_visto) { e->vfo_visto = v; e->vfo_ms = 0; } else if (e->vfo_ms < 100000u) e->vfo_ms += e->ms;
		if (t != e->msj_visto) { e->msj_visto = t; e->msj_ms = 0; } else if (e->msj_ms < 100000u) e->msj_ms += e->ms;
		e->ms = 0;
	}
	if (!puede || e->cerrada || e->fallos >= 10) return 0;        /* uno por vuelta: cada uno para el programa unas decenas de ms */
	if (e->aj_ms == 1 && !m->v.edita) {
		if (pon(e, m, f, &gu_ajustes, &m->aj, sizeof m->aj)) e->aj_ms = 0; else e->aj_ms = 5001;
		return 1;
	}
	if (e->vfo_visto != e->vfo && e->vfo_ms >= 15000u) {
		vfo_guardado_t *g = &e_vfo;
		vfo_a_guardar(&m->vfo, g);
		if (pon(e, m, f, &gu_vfo, g, sizeof *g)) e->vfo = e->vfo_visto;
		e->vfo_ms = 0;
		return 1;
	}
	if (e->msj_visto != e->msj && e->msj_ms >= 5000u) {
		if (pon(e, m, f, &gu_mensajes, &m->aprs.msj, sizeof m->aprs.msj)) e->msj = e->msj_visto;
		e->msj_ms = 0;
		return 1;
	}
	return 0;
}
