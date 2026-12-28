/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "aprs.h"
#include <string.h>
#include "ax25.h"
#include "gps.h"
#include "trama.h"

#define QUE_NADA (-1)
#define QUE_BALIZA 32000
#define HUECO_MS 1500u          /* entre dos nuestras, para que puedan contestar */

void aprs_inicio(aprs_t *a, const bcn_cfg_t *cfg, uint32_t semilla)
{
	memset(a, 0, sizeof *a);
	baliza_inicio(&a->bcn, cfg, semilla);
	msj_inicio(&a->msj, semilla);
	trama_mio(cfg->indicativo, cfg->ssid, a->yo);
	a->azar = semilla; a->que = QUE_NADA;
}
static uint16_t huella(const uint8_t *f, int len)       /* origen e información: ni ruta ni destino */
{
	uint32_t h = 2166136261u;
	for (int i = 7; i < 14; i++) h = (h ^ (f[i] & (i == 13 ? 0x1E : 0xFF))) * 16777619u;
	for (int i = ax25_addr_end(f, len); i < len; i++) h = (h ^ f[i]) * 16777619u;
	return (uint16_t)(h ^ h >> 16);
}
int aprs_oida(aprs_t *a, const uint8_t *f, int len)
{
	static aprs_pkt_t p;
	if (len > AX25_MAX || !ax25_is_ui(f, len) || !aprs_parse(f, len, &p)) return APRS_NADA;
	a->tramas++;
	if (a->yo[0] && !strcmp(p.src, a->yo)) {        /* la nuestra, que vuelve de un digipeater */
		if (p.via[0] && !p.third) { memcpy(a->repetida_por, p.via, sizeof a->repetida_por); a->repetida_s = a->s; }
		return APRS_NADA;
	}
	const int antes = est_busca(&a->est, p.src), era = antes >= 0 && a->est.e[antes].fl & EST_EMERG;
	const estacion_t *e = est_oida(&a->est, &p, huella(f, len), a->s);
	a->nueva[0] = 0;
	if (e && e->veces == 1) { strncpy(a->nueva, e->call, sizeof a->nueva - 1); a->nueva[sizeof a->nueva - 1] = 0; }   /* veces 1: primera vez que se oye (estación u objeto) */
	if (a->yo[0] && msj_recibe(&a->msj, a->yo, &p, a->s, gps.tod_ok ? gps.hour : 255, gps.minute)) return APRS_MENSAJE;
	if (e && e->fl & EST_EMERG && !era) return APRS_EMERGENCIA;
	return e ? APRS_ESTACION : APRS_NADA;
}
int aprs_tic(aprs_t *a, uint32_t ms, int abierta, uint8_t *out, int max)
{
	const uint32_t t = a->ms + ms;
	a->s += t / 1000u; a->ms = (uint16_t)(t % 1000u);
	msj_tic(&a->msj, a->s);
	if (baliza_tic(&a->bcn, ms, abierta)) a->bcn_pide = 1;
	if (!a->bcn_mano && baliza_espera(&a->bcn, abierta) != BCN_LISTA) a->bcn_pide = 0;
	if (a->bcn_mano && baliza_espera_mano(&a->bcn, abierta) != BCN_LISTA) a->bcn_mano = a->bcn_pide = 0;
	a->pausa_ms = a->pausa_ms > ms ? a->pausa_ms - ms : 0;
	if (!abierta || a->pausa_ms) return 0;
	char info[96];
	int q, n = msj_sale(&a->msj, a->s, info, (int)sizeof info, &q);
	if (n) {
		n = trama_arma(a->bcn.cfg.indicativo, a->bcn.cfg.ssid, a->bcn.cfg.ruta, TOCALL, info, n, out, max);
		if (n) a->que = (int16_t)q;
		return n;
	}
	if (!a->bcn_pide) return 0;
	n = baliza_trama(&a->bcn, out, max);
	a->bcn_pide = 0;
	if (n) a->que = QUE_BALIZA;
	return n;
}
void aprs_salio(aprs_t *a)
{
	if (a->que == QUE_NADA) return;
	if (a->que == QUE_BALIZA) { baliza_hecha(&a->bcn); a->bcn_pide = a->bcn_mano = 0; } else msj_hecho(&a->msj, a->que, a->s);
	a->que = QUE_NADA; a->pausa_ms = HUECO_MS;
}
void aprs_ocupado(aprs_t *a)
{
	if (a->que == QUE_BALIZA) a->bcn_pide = 1;
	a->que = QUE_NADA;
	a->azar = a->azar * 1103515245u + 12345u;
	a->pausa_ms = 1000u + (a->azar >> 16) % 4000u;
}
void aprs_config(aprs_t *a, const bcn_cfg_t *cfg)
{
	baliza_config(&a->bcn, cfg);
	trama_mio(cfg->indicativo, cfg->ssid, a->yo);
}
bcn_espera_t aprs_baliza_ya(aprs_t *a, int abierta)
{
	const bcn_espera_t e = baliza_espera_mano(&a->bcn, abierta);
	if (e == BCN_LISTA) a->bcn_pide = a->bcn_mano = 1;
	return e;
}
int aprs_mensaje(aprs_t *a, const char *para, const char *texto)
{
	return msj_escribe(&a->msj, a->yo, para, texto, a->s, gps.tod_ok ? gps.hour : 255, gps.minute);
}
