/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "estaciones.h"
#include <string.h>
#include "geo.h"

static void copia(char *d, const char *s, unsigned max) { unsigned i = 0; for (; s[i] && i < max - 1; i++) d[i] = s[i]; d[i] = 0; }
int est_busca(const est_t *t, const char *call)
{
	for (int i = 0; i < t->n; i++) if (!(t->e[i].fl & EST_OBJ) && !strcmp(t->e[i].call, call)) return i;
	return -1;
}
void est_quita(est_t *t, int i)
{
	if (i < 0 || i >= t->n) return;
	memmove(&t->e[i], &t->e[i + 1], sizeof t->e[0] * (size_t)(t->n - 1 - i));
	t->n--;
}
int est_wx(const estacion_t *e) { return e->wx_temp != APRS_NOTEMP || e->wx_wind >= 0 || e->wx_hum >= 0 || e->wx_press > 0; }

static estacion_t *hueco(est_t *t)      /* lleno: sale la que hace más que no se oye; las favoritas, las últimas */
{
	if (t->n < N_EST) return &t->e[t->n++];
	int k = 0;
	for (int i = 1; i < N_EST; i++) {
		const int f = t->e[i].fl & EST_FAV, g = t->e[k].fl & EST_FAV;
		if (f != g ? !f : t->e[i].oida_s < t->e[k].oida_s) k = i;
	}
	return &t->e[k];
}
/* Rumbo y velocidad de la posición anterior a esta, con los límites de la app: de 10 s a 30 min, y 40 m como mínimo */
static void movimiento(estacion_t *e, int32_t lat, int32_t lon, uint32_t s)
{
	if (e->lat == APRS_NOPOS || s - e->pos_s < 10 || s - e->pos_s > 1800) { e->rumbo = e->vel = -1; e->fl &= (uint8_t)~EST_CALC; return; }
	const uint32_t m = geo_metres_e5(e->lat, e->lon, lat, lon), kmh = m > 700000u ? 9999u : m * 36u / ((s - e->pos_s) * 10u);
	e->rumbo = -1; e->vel = -1; e->fl &= (uint8_t)~EST_CALC;
	if (kmh > 1200) return;         /* un salto: posición mala */
	e->fl |= EST_CALC;
	e->vel = m < 40 ? 0 : (int16_t)kmh;
	if (e->vel) e->rumbo = (int16_t)geo_bearing_e5(e->lat, e->lon, lat, lon);
}
estacion_t *est_oida(est_t *t, const aprs_pkt_t *p, uint16_t huella, uint32_t s)
{
	const int obj = p->type == AP_OBJECT || p->type == AP_ITEM;
	const char *n = obj ? p->name : p->src;
	t->nueva = 0;
	if (!n[0]) return 0;
	int i = 0;
	while (i < t->n && ((t->e[i].fl & EST_OBJ) != (obj ? EST_OBJ : 0) || strcmp(t->e[i].call, n))) i++;
	if (obj && p->killed) { if (i < t->n) est_quita(t, i); return 0; }
	estacion_t *e;
	if (i < t->n) e = &t->e[i];
	else {
		e = hueco(t); t->nueva = 1;
		memset(e, 0, sizeof *e);
		copia(e->call, n, sizeof e->call);
		e->lat = e->lon = APRS_NOPOS; e->alt = -32768; e->rumbo = e->vel = -1; e->mice = MICE_N;
		e->wx_temp = APRS_NOTEMP; e->wx_dir = e->wx_wind = e->wx_gust = e->wx_hum = e->wx_press = e->wx_rain = -1;
		e->fl = obj ? EST_OBJ : 0;
	}
	if (e->veces && e->huella == huella && s - e->oida_s < 30) return e;   /* la misma, repetida: vale la primera, con su vía */
	e->huella = huella; e->oida_s = s;
	if (e->veces < 0xFFFF) e->veces++;
	copia(e->via, p->via, sizeof e->via);
	if (p->third || !strncmp(p->via, "TCP", 3)) e->fl |= EST_IS; else e->fl &= (uint8_t)~EST_IS;
	if (obj) copia(e->dueno, p->src, sizeof e->dueno);
	if (p->dev && !obj) e->dev = p->dev;
	if (p->msg_cap) e->fl |= EST_MSG;
	const int mensaje = p->type == AP_MSG || p->type == AP_ACK || p->type == AP_REJ || p->type == AP_BULLETIN || p->type == AP_QUERY;
	if (mensaje) { if (p->type != AP_BULLETIN) e->fl |= EST_MSG; return e; }     /* el texto de un mensaje no es de la ficha */
	if (p->sym_c) { e->sim_t = p->sym_t; e->sim_c = p->sym_c; }
	if (p->lat != APRS_NOPOS && p->lon != APRS_NOPOS) {
		if (p->speed > 0 && p->course >= 0) { e->vel = p->speed; e->rumbo = (int16_t)(p->course % 360); e->fl &= (uint8_t)~EST_CALC; }
		else movimiento(e, p->lat, p->lon, s);
		e->lat = p->lat; e->lon = p->lon; e->pos_s = s;
		if (p->type == AP_MICE) e->mice = p->mice;
		if (p->emergency) e->fl |= EST_EMERG; else e->fl &= (uint8_t)~EST_EMERG;
	}
	if (p->alt != APRS_NOALT && p->alt > -1000 && p->alt < 32000) e->alt = (int16_t)p->alt;
	if (p->text[0]) copia(e->texto, p->text, sizeof e->texto);
	if (p->wx_temp != APRS_NOTEMP || p->wx_wind >= 0 || p->wx_hum >= 0 || p->wx_press > 0) {
		e->wx_temp = p->wx_temp; e->wx_dir = p->wx_dir; e->wx_wind = p->wx_wind; e->wx_gust = p->wx_gust;
		e->wx_hum = p->wx_hum; e->wx_press = p->wx_press; e->wx_rain = p->wx_rain;
	}
	return e;
}
int est_orden(const est_t *t, int orden, int hay, int32_t lat, int32_t lon, uint8_t ix[N_EST])
{
	uint32_t d[N_EST];
	for (int i = 0; i < t->n; i++) d[i] = hay && t->e[i].lat != APRS_NOPOS ? geo_metres_e5(lat, lon, t->e[i].lat, t->e[i].lon) : 0xFFFFFFFFu;
	for (int i = 0; i < t->n; i++) {
		int j = i;
		const estacion_t *a = &t->e[i];
		for (; j; j--) {
			const estacion_t *b = &t->e[ix[j - 1]];
			int antes;
			if ((a->fl ^ b->fl) & EST_EMERG) antes = a->fl & EST_EMERG;    /* una emergencia va siempre arriba */
			else if (orden == ORD_CALL) antes = strcmp(a->call, b->call) < 0;
			else if (orden == ORD_DIST && d[i] != d[ix[j - 1]]) antes = d[i] < d[ix[j - 1]];
			else antes = a->oida_s > b->oida_s;
			if (!antes) break;
			ix[j] = ix[j - 1];
		}
		ix[j] = (uint8_t)i;
	}
	return t->n;
}
