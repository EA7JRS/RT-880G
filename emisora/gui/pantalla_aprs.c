/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* S.LIST, ficha de estación, mensajes, conversación, escribir y textos rápidos */
#include <string.h>
#include "geo.h"
#include "gps.h"
#include "piezas.h"
#include "simb.h"

const char *const textos_rapidos[] = { "QRV", "QRT", "On my way", "Call me", "73", "OK", "Thanks", "QSY?" };     /* los de WAVE-X+ */
const int n_rapidos = sizeof textos_rapidos / sizeof textos_rapidos[0];

/* ---- piezas ---- */
static color_t rojizo(color_t c)        /* de noche, la luz del color, en rojo */
{
	const int y = ((c >> 11) * 2 * 5 + (c >> 5 & 63) * 9 + (c & 31) * 2 * 2) / 16;
	return (color_t)((8 + y * 20 / 63) << 11 | (y / 6) << 5 | y / 12);
}
void simbolo(lienzo_t *l, const tema_t *t, int x, int y, char tab, char cod)
{
	simbolo_t sb;                   /* de la flash externa, cada vez: la pantalla se dibuja por franjas y no hay sitio para tenerlos */
	const int i = simb_busca(tab != '/', (uint8_t)cod);
	const int sobre = tab != '/' && tab != '\\' && tab > 32;
	if (i < 0 || !simb_lee(i, &sb)) {       /* no está dibujado, o no se han cargado: su código en un cuadro */
		const char s[3] = { cod > 32 ? tab : '?', cod > 32 ? cod : 0, 0 };
		caja(l, x + 1, y + 2, 22, 20, 4, t->tecla, t->tborde);
		texto_c(l, &letra12, x + 12, y + 5, s, t->tenue);
		return;
	}
	const simbolo_t *s = &sb;
	for (int j = 0; j < SIM_LADO; j++) {
		const int yy = y + j - l->y0;
		if (yy < 0 || yy >= FRANJA) continue;
		for (int q = 0; q < SIM_LADO; q++) {
			const int n = j * SIM_LADO + q, c = n & 1 ? s->px[n / 2] >> 4 : s->px[n / 2] & 15;
			color_t *p = l->px + yy * ANCHO + x + q;
			if (x + q >= 0 && x + q < ANCHO) *p = mezcla(t->noche ? rojizo(s->c[c]) : s->c[c], *p, s->a[c]);
		}
	}
	if (sobre) {
		const char c[2] = { tab, 0 };
		const int w = texto_ancho(&letra15, c);
		texto(l, &letra15, x + 13 - w / 2, y + 4, c, RGB(0x000000));
		texto(l, &letra15, x + 12 - w / 2, y + 3, c, RGB(0xFFFFFF));
	}
}
void edad(txt_t *o, uint32_t s)
{
	if (s < 60) { num(o, (int32_t)s, 1); mas(o, "s"); }
	else if (s < 3600) { num(o, (int32_t)(s / 60), 1); mas(o, "m"); }
	else { num(o, (int32_t)(s / 3600 > 99 ? 99 : s / 3600), 1); mas(o, "h"); }
}
void lejos(txt_t *o, uint32_t m)
{
	if (m < 1000) { num(o, (int32_t)m, 1); mas(o, " m"); }
	else if (m < 100000) { deci(o, (int32_t)((m + 50) / 100), 1); mas(o, " km"); }
	else { num(o, (int32_t)((m + 500) / 1000), 1); mas(o, " km"); }
}
void aguja(lienzo_t *l, int cx, int cy, int r, int g, color_t c)         /* flecha rellena; en puntos */
{
	int x, y, x2, y2, x3, y3;
	polar(cx * 8, cy * 8, r * 8, g, &x, &y); polar(cx * 8, cy * 8, r * 8, g + 145, &x2, &y2); polar(cx * 8, cy * 8, r * 8, g - 145, &x3, &y3);
	triangulo(l, x, y, x2, y2, x3, y3, c);
}
int aqui(const vista_t *v, int32_t *la, int32_t *lo)
{
	const bcn_cfg_t *c = &v->aprs->bcn.cfg;
	if (c->a_mano) { *la = c->lat_e5; *lo = c->lon_e5; return 1; }
	return gps_best(la, lo);
}
void botones(lienzo_t *l, const vista_t *v, const tema_t *t, const char *a, const char *b, const char *c)
{
	const char *const n[3] = { a, b, c };
	for (int i = 0; i < 3; i++) {
		const int act = v->boton == i && n[i][0];
		caja(l, 3 + i * 79, 253, 76, 28, 6, act ? t->cian : t->tecla, act ? t->cian : t->tborde);
		texto_c(l, &letra15, 41 + i * 79, 258, n[i], act ? t->fondo : t->texto);
	}
}
void barra(lienzo_t *l, const tema_t *t, int n, int ver, int arriba)     /* por dónde va la lista */
{
	if (n <= ver) return;
	const int h = 238 * ver / n;
	rect(l, 238, 45 + (238 - h) * arriba / (n - ver), 2, h, t->tenue);
}
int primera(int sel, int n, int ver) { int a = sel - ver / 2; if (a > n - ver) a = n - ver; return a < 0 ? 0 : a; }

/* ---- S.LIST ---- */
static void resumen(const estacion_t *e, txt_t *o)
{
	if (est_wx(e)) {
		if (e->wx_temp != APRS_NOTEMP) { deci(o, e->wx_temp, 1); mas(o, "\xB0" "C  "); }
		if (e->wx_wind >= 0) { if (e->wx_dir >= 0) { mas(o, rosa(e->wx_dir)); mas(o, " "); } num(o, e->wx_wind, 1); mas(o, " km/h"); }
	} else if (e->vel > 0) {
		if (e->fl & EST_CALC) mas(o, "~");
		num(o, e->vel, 1); mas(o, " km/h");
		if (e->rumbo >= 0) { mas(o, " "); mas(o, rosa(e->rumbo)); }
	} else if (e->texto[0]) mas(o, e->texto);
	else if (e->dev) mas(o, e->dev);
}
int lista_est(const vista_t *v, uint8_t ix[N_EST])
{
	const est_t *s = &v->aprs->est;
	int32_t la = 0, lo = 0;
	const int hay = aqui(v, &la, &lo), n = est_orden(s, v->orden, hay, la, lo, ix);
	if (!v->solo_wx) return n;
	int k = 0;
	for (int i = 0; i < n; i++) if (est_wx(&s->e[ix[i]])) ix[k++] = ix[i];
	return k;
}
void estaciones(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const on[N_ORD] = { "TIME", "DIST", "CALL" };
	const est_t *s = &v->aprs->est;
	/* las distancias se calculan una vez por pantalla, en la primera franja, y no en las cuarenta */
	static uint8_t ix[N_EST]; static uint32_t dist[N_EST]; static int16_t dem[N_EST]; static int n, hay;
	if (l->y0 == 0) {
		int32_t la = 0, lo = 0;
		hay = aqui(v, &la, &lo); n = lista_est(v, ix);
		for (int i = 0; i < n && hay; i++) {
			const estacion_t *e = &s->e[ix[i]];
			if (e->lat == APRS_NOPOS) continue;
			dist[i] = geo_metres_e5(la, lo, e->lat, e->lon); dem[i] = (int16_t)geo_bearing_e5(la, lo, e->lat, e->lon);
		}
	}
	int x = texto(l, &letra18, 6, 20, v->solo_wx ? "WEATHER" : "STATIONS", t->texto);
	txt_t c = { "", 0 }; num(&c, n, 1);
	texto(l, &letra15, x + 6, 22, c.t, t->tenue);
	for (int i = 0; i < N_ORD; i++) {
		const int act = i == v->orden;
		caja(l, 114 + i * 42, 22, 40, 20, 9, act ? t->cian : t->fondo, act ? t->cian : t->tborde);
		texto_c(l, &letra15, 134 + i * 42, 23, on[i], act ? t->fondo : t->tenue);
	}
	if (!n) { texto_c(l, &letra18, 120, 140, "NOTHING HEARD YET", t->apagado); return; }
	const int sel = v->sel < n ? v->sel : n - 1, a = primera(sel, n, 6);
	for (int i = a; i < n && i < a + 6; i++) {
		const estacion_t *e = &s->e[ix[i]];
		const int y = 45 + (i - a) * 40, act = i == sel, em = e->fl & EST_EMERG;
		if (y >= l->y0 + FRANJA || y + 38 <= l->y0) continue;
		caja(l, 3, y, 233, 38, 6, act ? t->tecla : t->panel, em ? t->rojo : act ? t->cian : t->borde);
		simbolo(l, t, 8, y + 7, e->sim_t, e->sim_c);
		int q = texto(l, &letra18, 38, y, e->call, em ? t->rojo : t->texto);
		if (e->fl & EST_FAV) q = texto(l, &letra18, q + 4, y + 2, "*", t->ambar);
		if (e->fl & EST_OBJ) texto(l, &letra12, q + 5, y + 5, "OBJ", t->tenue);
		else if (e->fl & EST_IS) texto(l, &letra12, q + 5, y + 5, "INET", t->tenue);
		txt_t r = { "", 0 }, d = { "", 0 }, h = { "", 0 };
		if (em) mas(&r, "EMERGENCY"); else resumen(e, &r);
		edad(&h, v->aprs->s - e->oida_s);
		texto_corta(l, &letra12, 38, y + 21, 158, r.t, em ? t->rojo : est_wx(e) ? t->cian : e->vel > 0 ? t->verde : t->tenue);
		texto_d(l, &letra12, 230, y + 21, h.t, t->tenue);
		if (hay && e->lat != APRS_NOPOS) {
			lejos(&d, dist[i]);
			texto_d(l, &mono13, 214, y + 5, d.t, t->texto);
			aguja(l, 224, y + 12, 8, dem[i], t->ambar);
		}
	}
	barra(l, t, n, 6, a);
}

/* ---- la ficha ---- */
void casilla(lienzo_t *l, const tema_t *t, int i, int y, const char *n, const txt_t *v)
{
	const int x = 3 + i * 79;
	caja(l, x, y, 76, 34, 6, t->panel, t->borde);
	texto(l, &letra12, x + 6, y + 1, n, t->tenue);
	texto(l, &letra18, x + 6, y + 12, v->n ? v->t : "---", v->n ? t->texto : t->apagado);
}
void rumbo_a(lienzo_t *l, const vista_t *v, const tema_t *t, int y, int32_t lat, int32_t lon, int hay)
{
	int32_t la, lo;
	const int cy = y + 33;
	caja(l, 3, y, 234, 66, 6, t->panel, t->borde);
	aro(l, 38 * 8, cy * 8, 27 * 8, 10, t->tborde);
	for (int g = 0; g < 360; g += 90) { int a, b, c, d; polar(304, cy * 8, 26 * 8, g, &a, &b); polar(304, cy * 8, 21 * 8, g, &c, &d); linea(l, a, b, c, d, 14, g ? t->tenue : t->rojo); }
	txt_t r = { "", 0 }, d = { "", 0 };
	if (hay && aqui(v, &la, &lo)) {
		const int g = geo_bearing_e5(la, lo, lat, lon);
		aguja(l, 38, cy, 17, g, t->ambar);
		num(&r, g, 3); mas(&r, "\xB0 "); mas(&r, rosa(g)); lejos(&d, geo_metres_e5(la, lo, lat, lon));
	}
	texto(l, &letra12, 74, y + 3, "BEARING", t->tenue); texto(l, &mono18, 74, y + 14, r.n ? r.t : "---", r.n ? t->ambar : t->apagado);
	texto_d(l, &letra12, 231, y + 3, "DISTANCE", t->tenue); texto_d(l, &mono18, 231, y + 14, d.n ? d.t : "---", d.n ? t->texto : t->apagado);
	char loc[10] = "------";
	if (hay) geo_locator(lat, lon, 6, loc);
	texto(l, &letra12, 74, y + 35, "LOCATOR", t->tenue); texto(l, &mono13, 74, y + 49, loc, t->cian);
}
void ficha(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const est_t *s = &v->aprs->est;
	int i = 0;
	while (i < s->n && (strcmp(s->e[i].call, v->con) || !(s->e[i].fl & EST_OBJ) != !v->con_obj)) i++;
	if (i == s->n) { texto(l, &letra18, 6, 22, v->con, t->texto); texto_c(l, &letra18, 120, 140, "NO LONGER IN THE LIST", t->apagado); return; }
	const estacion_t *e = &s->e[i];
	const int em = e->fl & EST_EMERG, wx = est_wx(e);

	caja(l, 3, 21, 234, 48, 6, t->panel, em ? t->rojo : t->borde);
	simbolo(l, t, 9, 33, e->sim_t, e->sim_c);
	int x = texto(l, &letra18, 40, 22, e->call, em ? t->rojo : t->texto);
	if (e->fl & EST_FAV) texto(l, &letra18, x + 4, 24, "*", t->ambar);
	txt_t q = { "", 0 }, h = { "", 0 }, via = { "", 0 }, w = { "", 0 };
	if (em) mas(&q, "EMERGENCY"); else if (e->fl & EST_OBJ) { mas(&q, "OBJECT BY "); mas(&q, e->dueno); } else if (e->dev) mas(&q, e->dev); else mas(&q, "UNKNOWN DEVICE");
	texto_corta(l, &letra12, 40, 42, 110, q.t, em ? t->rojo : t->tenue);
	if (e->mice < MICE_N && !em) texto(l, &letra12, 40, 54, aprs_mice_names[e->mice], t->tenue);
	edad(&h, v->aprs->s - e->oida_s); mas(&h, " AGO");
	texto_d(l, &letra15, 231, 23, h.t, t->texto);
	if (e->fl & EST_IS) mas(&via, "FROM INTERNET"); else if (e->via[0]) { mas(&via, "VIA "); mas(&via, e->via); } else mas(&via, "DIRECT");
	texto_d(l, &letra12, 231, 41, via.t, e->via[0] || e->fl & EST_IS ? t->tenue : t->verde);
	num(&w, e->veces, 1); mas(&w, e->veces == 1 ? " PACKET" : " PACKETS");
	texto_d(l, &letra12, 231, 54, w.t, t->tenue);

	rumbo_a(l, v, t, 72, e->lat, e->lon, e->lat != APRS_NOPOS);
	if (e->alt != -32768) { txt_t a = { "", 0 }; num(&a, e->alt, 1); mas(&a, " m"); texto_d(l, &letra12, 231, 107, "ALTITUDE", t->tenue); texto_d(l, &mono13, 231, 121, a.t, t->texto); }

	int y = 141;
	txt_t c[6];
	memset(c, 0, sizeof c);
	if (wx) {
		if (e->wx_temp != APRS_NOTEMP) { deci(&c[0], e->wx_temp, 1); mas(&c[0], "\xB0" "C"); }
		if (e->wx_wind >= 0) { if (e->wx_dir >= 0) { mas(&c[1], rosa(e->wx_dir)); mas(&c[1], " "); } num(&c[1], e->wx_wind, 1); }
		if (e->wx_gust >= 0) num(&c[2], e->wx_gust, 1);
		if (e->wx_hum >= 0) { num(&c[3], e->wx_hum, 1); mas(&c[3], "%"); }
		if (e->wx_press > 0) deci(&c[4], e->wx_press, 1);
		if (e->wx_rain >= 0) deci(&c[5], e->wx_rain, 1);
		static const char *const nn[6] = { "TEMP", "WIND km/h", "GUST km/h", "HUMIDITY", "hPa", "RAIN mm/h" };
		for (int k = 0; k < 6; k++) casilla(l, t, k % 3, y + k / 3 * 37, nn[k], &c[k]);
		y += 74;
	} else {
		if (e->vel >= 0) { if (e->fl & EST_CALC) mas(&c[0], "~"); num(&c[0], e->vel, 1); mas(&c[0], " km/h"); }
		if (e->rumbo >= 0 && e->vel > 0) { num(&c[1], e->rumbo, 3); mas(&c[1], "\xB0 "); mas(&c[1], rosa(e->rumbo)); }
		mas(&c[2], e->fl & EST_OBJ ? "NO" : e->fl & EST_MSG ? "YES" : "?");
		casilla(l, t, 0, y, "SPEED", &c[0]); casilla(l, t, 1, y, "COURSE", &c[1]); casilla(l, t, 2, y, "MESSAGES", &c[2]);
		y += 37;
	}
	caja(l, 3, y, 234, 250 - y, 6, t->panel, t->borde);
	if (e->texto[0]) parrafo(l, &letra15, 10, y + 5, 220, 17, (250 - y - 6) / 17, e->texto, t->texto);
	else texto(l, &letra15, 10, y + 5, "NO COMMENT", t->apagado);
	botones(l, v, t, "GO TO", e->fl & EST_OBJ ? "" : "MESSAGE", e->fl & EST_FAV ? "UNPIN" : "PIN");
}

/* ---- mensajes ---- */
static const char *estado_msj(const vista_t *v, const mensaje_t *m, txt_t *o)
{
	switch (m->estado) {
	case MSJ_ESPERA: mas(o, v->tx_abierta ? "SENDING" : "WAITING TX"); break;
	case MSJ_ENVIADO: mas(o, "SENT "); num(o, m->envios, 1); mas(o, "/"); num(o, MSJ_ENVIOS, 1); break;
	case MSJ_CONFIRMADO: mas(o, "ACKED"); break;
	case MSJ_SIN_ACUSE: mas(o, "NO ACK"); break;
	case MSJ_RECHAZADO: mas(o, "REJECTED"); break;
	case MSJ_A_GRUPO: mas(o, "SENT"); break;
	case MSJ_PARADO: mas(o, "STOPPED"); break;
	default: break;
	}
	return o->t;
}
static color_t color_msj(const tema_t *t, const mensaje_t *m)
{
	return m->estado == MSJ_CONFIRMADO || m->estado == MSJ_A_GRUPO ? t->verde : m->estado == MSJ_SIN_ACUSE || m->estado == MSJ_RECHAZADO ? t->rojo : m->estado == MSJ_PARADO ? t->tenue : t->ambar;
}
static int nuestro(const mensaje_t *m) { return m->estado != MSJ_RECIBIDO && m->estado != MSJ_DE_GRUPO; }
void mensajes(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const msj_t *s = &v->aprs->msj;
	uint8_t ix[N_MSJ];
	const int n = msj_charlas(s, ix), nl = msj_sin_leer(s, 0);
	texto(l, &letra18, 6, 20, "MESSAGES", t->texto);
	if (nl) { txt_t q = { "", 0 }; num(&q, nl, 1); mas(&q, " UNREAD"); texto_d(l, &letra15, 234, 22, q.t, t->ambar); }
	if (!n) texto_c(l, &letra18, 120, 140, "NO MESSAGES", t->apagado);
	const int sel = v->sel < n ? v->sel : n - 1, a = primera(sel, n, 4);
	for (int i = a; i < n && i < a + 4; i++) {
		const mensaje_t *m = &s->m[ix[i]];
		const int y = 45 + (i - a) * 52, act = i == sel, k = msj_sin_leer(s, m->con), e = est_busca(&v->aprs->est, m->con);
		if (y >= l->y0 + FRANJA || y + 50 <= l->y0) continue;
		caja(l, 3, y, 233, 50, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		if (e >= 0) simbolo(l, t, 8, y + 13, v->aprs->est.e[e].sim_t, v->aprs->est.e[e].sim_c);
		else { caja(l, 9, y + 14, 22, 22, 11, t->fondo, t->tborde); texto_c(l, &letra15, 20, y + 15, aprs_group_addr(m->con) ? "#" : "?", t->tenue); }
		int x = texto(l, &letra18, 38, y + 1, m->con, t->texto);
		if (k) { txt_t q = { "", 0 }; num(&q, k, 1); caja(l, x + 6, y + 5, 16, 15, 7, t->ambar, t->ambar); texto_c(l, &letra12, x + 14, y + 5, q.t, t->fondo); }
		txt_t h = { "", 0 }, r = { "", 0 };
		if (m->viejo) { if (m->h < 24) { hms(&h, m->h, m->m, -1); mas(&h, "z"); } } else edad(&h, v->aprs->s - m->s);
		texto_d(l, &letra12, 230, y + 4, h.t, t->tenue);
		int w = 192;
		if (nuestro(m)) { estado_msj(v, m, &r); texto_d(l, &letra12, 230, y + 30, r.t, color_msj(t, m)); w -= texto_ancho(&letra12, r.t) + 6; }
		txt_t q = { "", 0 };
		if (nuestro(m)) mas(&q, "> "); else if (m->autor[0]) { mas(&q, m->autor); mas(&q, ": "); }
		mas(&q, m->texto);
		texto_corta(l, &letra15, 38, y + 25, w, q.t, k ? t->texto : t->tenue);
	}
	barra(l, t, n, 4, a);
	botones(l, v, t, "OPEN", "NEW", n ? "DELETE" : "");
}
void charla(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const msj_t *s = &v->aprs->msj;
	int32_t la, lo;
	const int e = est_busca(&v->aprs->est, v->con);
	int x = texto(l, &letra18, 6, 20, v->con, t->texto), ult = -1;
	txt_t d = { "", 0 };
	if (e >= 0 && v->aprs->est.e[e].lat != APRS_NOPOS && aqui(v, &la, &lo)) { lejos(&d, geo_metres_e5(la, lo, v->aprs->est.e[e].lat, v->aprs->est.e[e].lon)); mas(&d, "  "); }
	if (e >= 0) { edad(&d, v->aprs->s - v->aprs->est.e[e].oida_s); mas(&d, " ago"); }
	else if (aprs_group_addr(v->con)) mas(&d, "GROUP");
	if (x < 150) texto_d(l, &letra12, 234, 26, d.t, t->tenue);
	int y = 249, salta = v->desliza;
	for (int i = s->n - 1; i >= 0; i--) {
		const mensaje_t *m = &s->m[i];
		if (strcmp(m->con, v->con)) continue;
		if (ult < 0) ult = i;
		if (salta) { salta--; continue; }
		const int suyo = !nuestro(m), n = parrafo(0, &letra15, 0, 0, 176, 17, 6, m->texto, 0);
		int w = n > 1 ? 176 : texto_ancho(&letra15, m->texto);
		txt_t p = { "", 0 }, r = { "", 0 };
		if (m->autor[0]) { mas(&p, m->autor); mas(&p, "  "); }
		if (m->h < 24) { hms(&p, m->h, m->m, -1); mas(&p, "z"); } else if (!m->viejo) { edad(&p, v->aprs->s - m->s); mas(&p, " ago"); }
		if (!suyo) { mas(&p, "  "); estado_msj(v, m, &r); }
		const int wp = texto_ancho(&letra12, p.t) + texto_ancho(&letra12, r.t);
		if (w < wp) w = wp;
		const int alto = n * 17 + 19;
		y -= alto + 3;
		if (y < 43) break;
		const int bx = suyo ? 3 : 237 - w - 14;
		caja(l, bx, y, w + 14, alto, 7, suyo ? t->panelb : t->tecla, suyo ? t->cian : t->tborde);
		parrafo(l, &letra15, bx + 7, y + 2, 176, 17, 6, m->texto, t->texto);
		const int fx = texto(l, &letra12, bx + 7, y + alto - 16, p.t, t->tenue);
		if (r.n) texto(l, &letra12, fx, y + alto - 16, r.t, color_msj(t, m));
	}
	if (ult < 0) texto_c(l, &letra18, 120, 140, "NO MESSAGES", t->apagado);
	const int st = ult < 0 ? MSJ_RECIBIDO : s->m[ult].estado;
	botones(l, v, t, "WRITE", "QUICK", st == MSJ_ESPERA || st == MSJ_ENVIADO ? "STOP" : st == MSJ_SIN_ACUSE || st == MSJ_PARADO || st == MSJ_RECHAZADO ? "RESEND" : "");
}
void escribir(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const mo[N_ED] = { "ABC", "abc", "123" };
	static const editor_t nada;
	const editor_t *e = v->ed ? v->ed : &nada;
	if (v->titulo) texto(l, &letra18, 6, 20, v->titulo, t->texto);
	else { const int x = texto(l, &letra15, 6, 22, "TO", t->tenue); texto(l, &letra18, x + 6, 20, v->con, t->texto); }
	insignia(l, t, 200, 23, 34, mo[e->modo % N_ED], t->cian, 0);
	caja(l, 3, 45, 234, 82, 6, t->panel, t->cian);
	char b[72];
	int n = 0;
	for (; e->t[n]; n++) b[n] = e->t[n];
	b[n++] = '_'; b[n] = 0;
	parrafo(l, &letra18, 10, 47, 220, 20, 3, b, t->texto);
	txt_t c = { "", 0 }; num(&c, e->n, 1); mas(&c, "/"); num(&c, e->max, 1);
	texto_d(l, &letra12, 231, 111, c.t, e->n >= e->max ? t->rojo : t->tenue);
	/* las teclas de la radio, con lo que escribe cada una */
	static const char k[] = "123456789*0#";
	for (int i = 0; i < 12; i++) {
		const int kx = 3 + i % 3 * 79, y = 131 + i / 3 * 30, act = k[i] == e->ultima;
		const char s[2] = { k[i], 0 };
		caja(l, kx, y, 76, 28, 5, act ? t->ambar : t->tecla, act ? t->ambar : t->tborde);
		texto(l, &mono18, kx + 7, y + 3, s, act ? t->fondo : t->cian);
		const char *z = k[i] == '*' ? "DEL" : k[i] == '#' ? "Aa1" : k[i] == '0' ? "SPACE" : k[i] == '1' ? ".,?!-/:@" : editor_letras(k[i] - '0');
		txt_t u = { "", 0 };
		for (int j = 0; z[j]; j++) if (z[j] != k[i] || k[i] == '1') { char q[2] = { z[j], 0 }; if (e->modo == ED_MINUS && k[i] >= '2' && k[i] <= '9') q[0] = (char)(q[0] + 32); mas(&u, q); }
		texto_d(l, &letra12, kx + 70, y + 7, u.t, act ? t->fondo : t->tenue);
	}
	botones(l, v, t, v->titulo ? "OK" : "SEND", v->titulo ? "" : "QUICK", "CLEAR");
}
void rapidos(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const int x = texto(l, &letra18, 6, 20, "QUICK TEXT", t->texto);
	texto(l, &letra15, x + 8, 22, v->con, t->tenue);
	for (int i = 0; i < n_rapidos; i++) {
		const int y = 45 + i * 30, act = i == v->sel;
		const char s[2] = { (char)('1' + i), 0 };
		caja(l, 3, y, 234, 28, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		texto(l, &mono18, 11, y + 3, s, t->cian);
		texto(l, &letra18, 32, y + 2, textos_rapidos[i], t->texto);
	}
}
