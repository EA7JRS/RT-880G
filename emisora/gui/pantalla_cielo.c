/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Satélites y VOR */
#include <string.h>
#include "geo.h"
#include "gps.h"
#include "piezas.h"
#include "ibp.h"
#include "vor.h"
#include "vorid.h"

static void hora(txt_t *o, double jd)   /* hh:mm:ss UTC */
{
	const double d = jd + 0.5, f = d - (double)(int32_t)d;
	const int s = (int)(f * 86400 + 0.5) % 86400;
	hms(o, s / 3600, s / 60 % 60, s % 60);
}
static void falta(txt_t *o, double dias)        /* 12:34 minutos y segundos, o 2 h 05 */
{
	const int s = dias < 0 ? 0 : (int)(dias * 86400);
	if (s < 3600) hms(o, s / 60, s % 60, -1); else { num(o, s / 3600, 1); mas(o, "h "); num(o, s / 60 % 60, 2); mas(o, "m"); }
}
static void mhz(txt_t *o, uint32_t hz) { deci(o, (int32_t)((hz + 50) / 100), 4); }

int donde_sat(const vista_t *v, const uint8_t *ix, int n) { for (int i = 0; i < n; i++) if (!strncmp(satdefs[ix[i]].name, v->elegida, 15)) return i; return 0; }
void satelites(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static uint8_t ix[MAXSATS];
	const double jd = pasos_jd();
	if (l->y0 == 0) pasos_orden(ix, jd);
	const int n = nsats;
	int x = texto(l, &letra18, 6, 20, "SATELLITES", t->texto);
	txt_t c = { "", 0 }; num(&c, n, 1); texto(l, &letra15, x + 6, 22, c.t, t->tenue);
	if (n && jd != 0) {
		int ed = 0; for (int i = 0; i < n; i++) { const int k = sats_age_days(i, jd); if (k > ed) ed = k; }
		txt_t e = { "", 0 }; mas(&e, "DATA "); num(&e, ed, 1); mas(&e, ed == 1 ? " DAY OLD" : " DAYS OLD");
		texto_d(l, &letra12, 234, 25, e.t, ed > SAT_VIEJO ? t->ambar : t->tenue);
	}
	if (!n) { texto_c(l, &letra18, 120, 120, "NO SATELLITES LOADED", t->apagado); texto_c(l, &letra15, 120, 148, "Load them from the computer", t->tenue); return; }
	int32_t la, lo;
	if (jd == 0 || !aqui(v, &la, &lo)) { texto_c(l, &letra18, 120, 120, "WAITING FOR THE GPS", t->apagado); texto_c(l, &letra15, 120, 148, "Time and position are needed", t->tenue); return; }
	const int sel = donde_sat(v, ix, n), a = primera(sel, n, 6);
	for (int i = a; i < n && i < a + 6; i++) {
		const int k = ix[i] % MAXSATS, y = 45 + (i - a) * 40, act = i == sel;
		const pass_t *p = &passes[k];
		if (y >= l->y0 + FRANJA || y + 38 <= l->y0) continue;
		const int ya = p->state == 2 && p->rise_jd <= jd && p->set_jd > jd, viene = p->state == 2 && p->rise_jd > jd;
		caja(l, 3, y, 233, 38, 6, act ? t->tecla : t->panel, act ? t->cian : ya ? t->verde : t->borde);
		texto(l, &letra18, 12, y, satdefs[k].name, ya ? t->verde : t->texto);
		txt_t q = { "", 0 }, h = { "", 0 }, m = { "", 0 };
		if (ya) { mas(&q, "UP NOW"); falta(&h, p->set_jd - jd); }
		else if (viene) { hora(&q, p->rise_jd); q.t[5] = 0; q.n = 5; mas(&q, "z  "); mas(&q, rosa(p->rise_az)); mas(&q, " to "); mas(&q, rosa(p->set_az)); falta(&h, p->rise_jd - jd); }
		else mas(&q, p->state == 3 ? "No pass in 24 hours" : "Searching...");
		texto(l, &letra12, 12, y + 21, q.t, ya ? t->verde : t->tenue);
		texto_d(l, &mono18, 230, y + 1, h.t, ya ? t->verde : t->ambar);
		if (ya || viene) { mas(&m, "MAX "); num(&m, (int32_t)(p->max_el + .5), 1); mas(&m, "\xB0"); texto_d(l, &letra12, 230, y + 21, m.t, p->max_el >= 30 ? t->texto : t->tenue); }
	}
	barra(l, t, n, 6, a);
}

static void enlace(lienzo_t *l, const tema_t *t, int y, const char *n, uint32_t nominal, uint32_t hz, color_t c)
{
	caja(l, 3, y, 234, 36, 6, t->panel, t->borde);
	texto(l, &letra12, 10, y + 2, n, t->tenue);
	if (!nominal) { texto(l, &mono18, 10, y + 14, "---", t->apagado); return; }
	txt_t f = { "", 0 }, d = { "", 0 }, o = { "", 0 };
	mhz(&f, hz ? hz : nominal); texto(l, &mono18, 10, y + 14, f.t, c);
	const int32_t k = hz ? (int32_t)(hz - nominal) : 0;
	if (k >= 0) mas(&d, "+");
	deci(&d, k / 10, 2); mas(&d, " kHz");
	if (k < 0 && k > -1000 && d.t[0] != '-') { d.n = 0; mas(&d, "-"); deci(&d, -k / 10, 2); mas(&d, " kHz"); }
	texto_d(l, &mono13, 231, y + 17, d.t, t->ambar);
	mhz(&o, nominal); texto_d(l, &letra12, 231, y + 2, o.t, t->tenue);
}
void satelite(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const pg[3] = { "PASS", "SKY", "POINT" };
	const pasos_t *s = v->pas;
	const double jd = pasos_jd();
	if (s->cual >= nsats || jd == 0) { texto_c(l, &letra18, 120, 140, "WAITING FOR THE GPS", t->apagado); return; }
	const satdef_t *d = &satdefs[s->cual];
	const pass_t *p = &passes[s->cual];
	const look_t *k = &s->ahora;
	const int ya = s->hay && k->el > 0, hay = p->state == 2;
	texto_corta(l, &letra18, 6, 20, 98, d->name, ya ? t->verde : t->texto);
	for (int i = 0; i < 3; i++) {
		const int act = i == v->pag % 3;
		caja(l, 106 + i * 44, 22, 42, 20, 9, act ? t->cian : t->fondo, act ? t->cian : t->tborde);
		texto_c(l, &letra15, 127 + i * 44, 23, pg[i], act ? t->fondo : t->tenue);
	}
	txt_t az = { "", 0 }, el = { "", 0 }, c = { "", 0 }, r = { "", 0 };
	if (s->hay) { num(&az, (int32_t)(k->az + .5) % 360, 3); mas(&az, "\xB0 "); mas(&az, rosa((int)(k->az + .5) % 360)); num(&el, (int32_t)(k->el < 0 ? k->el - .5 : k->el + .5), 1); mas(&el, "\xB0"); num(&r, (int32_t)k->range_km, 1); mas(&r, " km"); }
	if (hay) falta(&c, ya || p->rise_jd <= jd ? p->set_jd - jd : p->rise_jd - jd);
	if (v->pag % 3 == 0) {
		caja(l, 3, 45, 234, 58, 6, t->panel, ya ? t->verde : t->borde);
		texto(l, &letra12, 10, 47, !hay ? "SEARCHING" : ya ? "SETS IN" : "RISES IN", t->tenue);
		texto(l, hay ? &num28 : &letra18, 10, 62, hay ? c.t : p->state == 3 ? "NONE IN 24 HOURS" : "...", ya ? t->verde : t->ambar);
		if (hay) { txt_t m = { "", 0 }; mas(&m, "MAX "); num(&m, (int32_t)(p->max_el + .5), 1); mas(&m, "\xB0"); texto_d(l, &mono18, 230, 56, m.t, t->texto); texto_d(l, &letra12, 230, 80, d->note, t->tenue); }
		static const char *const nn[3] = { "RISES", "HIGHEST", "SETS" };
		const double hh[3] = { p->rise_jd, p->max_jd, p->set_jd }; const int aa[3] = { p->rise_az, p->max_az, p->set_az };
		for (int i = 0; i < 3; i++) {
			txt_t h = { "", 0 }, z = { "", 0 };
			if (hay) { hora(&h, hh[i]); num(&z, aa[i], 3); mas(&z, "\xB0 "); mas(&z, rosa(aa[i])); }
			caja(l, 3 + i * 79, 106, 76, 48, 6, t->panel, t->borde);
			texto(l, &letra12, 9 + i * 79, 107, nn[i], t->tenue); texto(l, &mono13, 9 + i * 79, 121, hay ? h.t : "---", t->texto); texto(l, &letra12, 9 + i * 79, 137, z.t, t->ambar);
		}
		enlace(l, t, 157, "DOWNLINK (YOU HEAR)", d->down, s->bajada, t->verde);
		enlace(l, t, 196, "UPLINK (NOT SENT)", d->up, s->subida, t->tenue);
		caja(l, 3, 235, 234, 48, 6, t->panel, t->borde);
		txt_t q = { "", 0 }, tr = { "", 0 }, to = { "", 0 };
		const int ed = sats_age_days(s->cual, jd);
		mas(&q, "ORBIT DATA "); num(&q, ed, 1); mas(&q, ed == 1 ? " DAY OLD" : " DAYS OLD"); texto(l, &letra12, 10, 237, q.t, ed > SAT_VIEJO ? t->ambar : t->tenue);
		if (d->tone) { mas(&to, "TONE "); deci(&to, d->tone, 1); texto_d(l, &letra12, 231, 237, to.t, t->tenue); }
		mas(&tr, "TRIM "); if (s->ajuste_hz > 0) mas(&tr, "+"); num(&tr, s->ajuste_hz, 1); mas(&tr, " Hz"); texto(l, &letra15, 10, 251, tr.t, s->ajuste_hz ? t->ambar : t->texto);
		texto(l, &letra12, 10, 268, "UP / DOWN TRIM   * # PAGE   OK LISTEN IN VFO", t->tenue);
		return;
	}
	const int cx = 120 * 8, cy = 148 * 8, R = 84 * 8, punt = v->pag % 3 == 2, rum = (gps.hdg10 + 5) / 10 % 360, giro = punt && gps.hdg_conf ? rum : 0;
	caja(l, 3, 45, 234, 201, 6, t->panel, t->borde);
	aro(l, cx, cy, R, 12, t->tborde);
	if (!punt) { aro(l, cx, cy, R * 2 / 3, 8, t->borde); aro(l, cx, cy, R / 3, 8, t->borde); }
	for (int g = 0; g < 360; g += 30) { int x0, y0, x1, y1; polar(cx, cy, R, g - giro, &x0, &y0); polar(cx, cy, R - (g % 90 ? 40 : 64), g - giro, &x1, &y1); linea(l, x0, y0, x1, y1, 12, g ? t->tenue : t->rojo); }
	for (int i = 0; i < 4; i++) { static const char *const n4[4] = { "N", "E", "S", "W" }; int x, y; polar(cx, cy, R - 120, i * 90 - giro, &x, &y); texto_c(l, &letra15, x / 8, y / 8 - 9, n4[i], i ? t->tenue : t->rojo); }
	if (!punt) {
		int px = 0, py = 0;
		for (int i = 0; i < s->n_camino; i++) {
			int x, y; polar(cx, cy, R * (90 - s->cel[i]) / 90, s->caz[i], &x, &y);
			if (i) linea(l, px, py, x, y, 14, t->cian); else aro(l, x, y, 28, 28, t->cian);
			px = x; py = y;
		}
		if (ya) { int x, y; polar(cx, cy, (int)(R * (90 - k->el) / 90), (int)(k->az + .5), &x, &y); aro(l, x, y, 52, 52, t->verde); }
		texto(l, &letra12, 10, 47, "NORTH UP, ZENITH IN THE MIDDLE", t->tenue);
	} else {
		texto(l, &letra12, 10, 47, gps.hdg_conf ? gps.hdg_live ? "COURSE UP" : "LAST COURSE UP" : "NORTH UP: WALK TO TURN IT", gps.hdg_live ? t->tenue : t->ambar);
		const int ga = ya || !hay ? (int)(k->az + .5) : p->rise_az;     /* antes del paso, por dónde saldrá */
		int x, y, x2, y2, x3, y3;
		polar(cx, cy, 62 * 8, ga - giro, &x, &y); polar(cx, cy, 14 * 8, ga - giro + 130, &x2, &y2); polar(cx, cy, 14 * 8, ga - giro - 130, &x3, &y3);
		triangulo(l, x, y, x2, y2, x3, y3, ya ? t->verde : t->ambar);
		/* elevación, de abajo arriba */
		rect(l, 222, 70, 7, 150, t->tecla);
		const int e = ya ? (int)(k->el + .5) : 0;
		rect(l, 222, 220 - 150 * e / 90, 7, 150 * e / 90, t->verde);
		texto_c(l, &letra12, 225, 56, "90", t->tenue); texto_c(l, &letra12, 225, 221, "0", t->tenue);
	}
	caja(l, 3, 249, 234, 34, 6, t->panel, ya ? t->verde : t->borde);
	texto(l, &letra12, 10, 250, "AZIMUTH", t->tenue); texto(l, &mono13, 10, 265, az.t, t->ambar);
	texto(l, &letra12, 88, 250, "ELEV", t->tenue); texto(l, &mono13, 88, 265, el.t, ya ? t->verde : t->tenue);
	texto(l, &letra12, 124, 250, "RANGE", t->tenue); texto(l, &mono13, 124, 265, r.t, t->texto);
	texto_d(l, &letra12, 231, 250, ya ? "SETS IN" : "RISES IN", t->tenue); texto_d(l, &mono13, 231, 265, hay ? c.t : "---", ya ? t->verde : t->ambar);
}

/* La esfera de la tarjeta del VOR y de la IBP: el norte en rojo, marcas cada 30 grados */
static void esfera(lienzo_t *l, const tema_t *t, int cx, int cy, int R)
{
	aro(l, cx, cy, R, 10, t->tborde);
	for (int a = 0; a < 360; a += 30) { int x0, y0, x1, y1; polar(cx, cy, R, a, &x0, &y0); polar(cx, cy, R - (a % 90 ? 24 : 40), a, &x1, &y1); linea(l, x0, y0, x1, y1, 10, a ? t->tenue : t->rojo); }
}
/* ---- Balizas IBP (NCDXF / IARU): en Operación, sintonizada una de sus cinco frecuencias. Con la hora del GPS, cuál de las
 * 18 suena ahora (ibp.c, el mismo horario que WAVE-X+ y la app), su locator, a cuánto está y hacia dónde apuntar, como la
 * tarjeta del VOR ---- */
void baliza_ibp(lienzo_t *l, const vista_t *v, const tema_t *t, int y)
{
	const int k = ibp_band(v->vfo->l[v->vfo->activo].c.hz), hora = gps.tod_ok;
	const uint32_t sod = (uint32_t)gps.hour * 3600u + (uint32_t)gps.minute * 60u + gps.second;
	const int b = hora ? ibp_on_air(k, sod) : -1;
	int32_t la, lo, bl = 0, bo = 0;
	const int donde = b >= 0 && aqui(v, &la, &lo) && ibp_pos(b, &bl, &bo);
	const int cx = 40 * 8, cy = (y + 37) * 8, R = 31 * 8;
	caja(l, 3, y, 234, 74, 6, t->panel, b >= 0 ? t->verde : t->borde);
	esfera(l, t, cx, cy, R);
	const int rumbo = donde ? geo_bearing_e5(la, lo, bl, bo) : 0;
	if (donde) { int px, py; polar(cx, cy, R - 16, rumbo, &px, &py); linea(l, cx, cy, px, py, 22, t->verde); aro(l, px, py, 28, 28, t->verde); }
	aro(l, cx, cy, 22, 22, t->cian);
	txt_t c = { "IBP ", 4 }; mas(&c, ibp_band_name[k]); mas(&c, " NCDXF");
	texto(l, &letra12, 82, y + 3, c.t, t->tenue);
	texto(l, &mono18, 82, y + 16, b >= 0 ? ibp_beacons[b].call : "---", b >= 0 ? t->verde : t->apagado);
	texto_corta(l, &letra12, 82, y + 37, 78, b >= 0 ? ibp_beacons[b].grid : "NO GPS TIME", b >= 0 ? t->texto : t->ambar);
	if (b >= 0) {                   /* cuánto le queda y quién viene */
		txt_t r = { "", 0 }; num(&r, (int32_t)(10u - sod % 10u), 1); mas(&r, " s");
		texto_d(l, &letra12, 230, y + 3, "LEFT", t->tenue);
		texto_d(l, &mono18, 230, y + 16, r.t, t->texto);
		txt_t n = { "NEXT ", 5 }; mas(&n, ibp_beacons[ibp_on_air(k, sod + 10u)].call);
		texto_d(l, &letra12, 230, y + 37, n.t, t->tenue);
	}
	if (donde) {
		txt_t d = { "", 0 }; lejos(&d, geo_metres_e5(la, lo, bl, bo)); mas(&d, " "); num(&d, rumbo, 1); mas(&d, "\xB0 "); mas(&d, rosa(rumbo));
		texto(l, &letra12, 82, y + 56, d.t, t->texto);
	}
}

/* ---- VOR: en Operación, con el VFO entre 108 y 117,975 MHz ---- */
void radiofaro(lienzo_t *l, const vista_t *v, const tema_t *t, int y)
{
	const int ils = nav_de(&v->vfo->l[v->vfo->activo].c) == NAV_ILS, leida = vorid.estado != VID_NADA, segura = vorid.estado == VID_SEGURO;
	const int prueba = segura && !strcmp(vorid.id, "TEST"), bien = !ils && vor.estado == VOR_BIEN;       /* TEST: en mantenimiento, no vale */
	const uint16_t bueno = prueba ? t->ambar : t->verde;
	const int cx = 40 * 8, cy = (y + 37) * 8, R = 31 * 8;
	caja(l, 3, y, 234, 74, 6, t->panel, segura || bien ? bueno : t->borde);
	esfera(l, t, cx, cy, R);
	if (bien) { int px, py; polar(cx, cy, R - 16, (vor.radial10 + 5) / 10, &px, &py); linea(l, cx, cy, px, py, 22, bueno); aro(l, px, py, 28, 28, bueno); }
	aro(l, cx, cy, 22, 22, t->cian);
	/* la identificación solo vale leída igual dos veces */
	texto(l, &letra12, 82, y + 3, ils ? "ILS IDENT" : "VOR IDENT", t->tenue);
	texto(l, &mono18, 82, y + 16, leida ? vorid.id : "---", segura ? bueno : leida ? t->texto : t->apagado);
	/* con los datos de la flash: cómo se llama, a cuánto está y en qué radial nos pone el GPS */
	const faro_t *e = &v->faro;
	int32_t la, lo;
	const int donde = e->hay && !prueba && aqui(v, &la, &lo);
	if (e->hay && !prueba) texto_corta(l, &letra12, 82, y + 37, 78, e->nombre, t->verde);
	else texto(l, &letra12, 82, y + 37, prueba ? "OUT OF SERVICE" : segura ? "CONFIRMED" : leida ? "HEARD ONCE" : "LISTENING", segura ? bueno : t->tenue);
	txt_t r = { "", 0 };
	if (bien) deci(&r, vor.radial10, 1); else mas(&r, "---.-");
	static const char *const es[] = { "NO SIGNAL", "NO 30 Hz", "NO 9960 Hz", "UNSTEADY", "GOOD" };
	texto_d(l, &letra12, 230, y + 3, "RADIAL FROM", t->tenue);
	texto_d(l, &mono18, 230, y + 16, r.t, bien ? bueno : t->apagado);
	if (bien && donde) {
		txt_t g = { "GPS ", 4 }; deci(&g, faro_radial(e, la, lo, gps.have_time ? wmm_year(2000 + gps.year, gps.month, gps.day) : 2026.98), 1);
		texto_d(l, &letra12, 230, y + 37, g.t, t->texto);
	} else texto_d(l, &letra12, 230, y + 37, ils ? "NOT IN ILS" : es[vor.estado % 5], bien ? bueno : ils || vor.estado == VOR_NADA ? t->tenue : t->ambar);
	if (donde) {
		txt_t d = { "", 0 }; lejos(&d, geo_metres_e5(la, lo, e->lat, e->lon)); mas(&d, " "); mas(&d, rosa(geo_bearing_e5(la, lo, e->lat, e->lon)));
		texto(l, &letra12, 82, y + 56, d.t, t->texto); texto_d(l, &letra12, 230, y + 56, "NOT FOR NAVIGATION", t->ambar);
	} else texto_c(l, &letra12, 156, y + 56, "NOT FOR NAVIGATION", t->ambar);
}
