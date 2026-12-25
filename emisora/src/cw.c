/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "cw.h"
#include "cwkeyer.h"

static const uint8_t peso10[] = { 25, 28, 30, 32, 35, 40, 45 };
static const uint16_t pausa_ms[] = { 500, 800, 1000, 1500, 2000 };

static int wpm(const cw_cfg_t *c) { return c->wpm < CW_WPM_MIN ? CW_WPM_MIN : c->wpm > CW_WPM_MAX ? CW_WPM_MAX : c->wpm; }
void cw_config(const cw_cfg_t *c)
{
	cwkeyer_config(c->manip <= CWK_IAMBIC_B ? c->manip : CWK_STRAIGHT, wpm(c), peso10[c->peso < sizeof peso10 ? c->peso : 2]);
	cwkeyer_acs(c->acs);
}
uint16_t cw_pausa_ms(const cw_cfg_t *c) { return pausa_ms[c->pausa < sizeof pausa_ms / sizeof pausa_ms[0] ? c->pausa : 1]; }
void cw_suelta(cw_t *k) { k->tx = k->abajo = k->suena = 0; k->queda_ms = 0; cwkeyer_reset(); }

cw_estado_t cw_tic(cw_t *k, const cw_cfg_t *c, uint32_t ms, int lat1, int lat2, int puede)
{
	const int punto = c->palas ? lat2 : lat1, raya = c->palas ? lat1 : lat2;
	const int abajo = cwkeyer_tick(ms, punto != 0, raya != 0);
	const int sale = puede && !c->practica;
	k->abajo = (uint8_t)abajo;
	if (!sale) k->tx = 0;                   /* si deja de poderse a medias, se corta ya */
	else if (abajo) { k->tx = 1; k->queda_ms = cw_pausa_ms(c); }
	else if (k->tx) { if (k->queda_ms > ms) k->queda_ms = (uint16_t)(k->queda_ms - ms); else k->tx = 0; }
	/* como en el DM-32: se oye lo que sale; en práctica, siempre (y a volumen medio si el tono local está quitado) */
	k->suena = (uint8_t)(!abajo ? 0 : c->practica ? (c->local ? c->local & 3 : 2) : k->tx ? c->local & 3 : 0);
	return !k->tx ? CW_RX : abajo ? CW_ABAJO : CW_ARRIBA;
}
