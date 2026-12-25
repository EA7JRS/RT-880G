/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Mapa: nosotros en el centro y las estaciones alrededor, a escala. Sin fondo cartográfico. */
#include <string.h>
#include "fmath.h"
#include "geo.h"
#include "gps.h"
#include "piezas.h"

const uint32_t alcance_m[] = { 500, 1000, 2000, 5000, 10000, 20000, 50000, 100000, 200000, 500000 };
const int n_alcances = sizeof alcance_m / sizeof alcance_m[0];

#define CX 120
#define CY 150
#define R 94                    /* puntos hasta el aro de fuera */

/* Lo que se calcula una vez por pantalla */
static struct {
	int hay, n, sel, fuera, giro;
	struct { int16_t x, y; uint8_t i, nom; uint16_t g; uint32_t m; } e[N_EST];           /* la más cercana, primero */
	struct { int16_t x, y; } r[N_RASTRO]; int nr;
	struct { int16_t x, y; uint8_t dsc, grave; } s[NDSC + NB406]; int ns;   /* buques y balizas en apuros */
	int16_t dx, dy, tx[N_EST]; uint8_t d; uint32_t dm; uint16_t dg;
} c;
static void situa(int32_t la, int32_t lo, int32_t a, int32_t o, uint32_t alc, int16_t *x, int16_t *y, uint32_t *m, uint16_t *g)
{
	const uint32_t mm = geo_metres_e5(la, lo, a, o);
	const int gg = geo_bearing_e5(la, lo, a, o);
	const double d = (double)mm * R / alc, t = (gg - c.giro) * M_PI_D / 180.0, s = m_sin(t) * d, q = m_cos(t) * d;
	*x = (int16_t)(d > 2000 ? 9999 : CX + (int)(s < 0 ? s - .5 : s + .5)); *y = (int16_t)(d > 2000 ? 9999 : CY - (int)(q < 0 ? q - .5 : q + .5));
	*m = mm; *g = (uint16_t)gg;
}
static int dentro(int x, int y) { return x > 14 && x < 226 && y > 58 && y < 246; }
/* Qué nombres caben sin tapar otro nombre ni otro símbolo: primero la elegida, luego las más cercanas */
static void nombres(const vista_t *v)
{
	for (int j = -1; j < c.n; j++) {
		const int k = j < 0 ? c.sel : j;
		if (k < 0 || (j >= 0 && j == c.sel) || !dentro(c.e[k].x, c.e[k].y)) continue;
		const estacion_t *e = &v->aprs->est.e[c.e[k].i];
		const int w = texto_ancho(&letra12, e->call), y = c.e[k].y + 13;
		int x = c.e[k].x - w / 2, cabe = y + 12 < 255;
		if (x < 7) x = 7;
		if (x + w > 233) x = 233 - w;
		if (j < 0 && !cabe) cabe = 1;           /* la elegida, siempre: se dibuja encima */
		else for (int i = 0; i < c.n && cabe && j >= 0; i++) {
			if (i == k || !dentro(c.e[i].x, c.e[i].y)) continue;
			if (c.e[i].x + 11 > x && c.e[i].x - 11 < x + w && c.e[i].y + 11 > y && c.e[i].y - 11 < y + 11) cabe = 0;
			if (c.e[i].nom && c.tx[i] - 3 < x + w && c.tx[i] + texto_ancho(&letra12, v->aprs->est.e[c.e[i].i].call) + 3 > x && c.e[i].y + 13 < y + 11 && c.e[i].y + 24 > y) cabe = 0;
		}
		if (j >= 0 && CX + 9 > x && CX - 9 < x + w && CY + 9 > y && CY - 9 < y + 11) cabe = 0;  /* ni a nosotros */
		c.e[k].nom = (uint8_t)cabe; c.tx[k] = (int16_t)x;
	}
}
static void prepara(const vista_t *v)
{
	int32_t la, lo;
	uint32_t m; uint16_t g;
	uint8_t ix[N_EST];
	memset(&c, 0, sizeof c);
	c.hay = aqui(v, &la, &lo);
	if (!c.hay) return;
	c.giro = v->rumbo_arriba && gps.hdg_conf ? (gps.hdg10 + 5) / 10 % 360 : 0;
	const uint32_t alc = alcance_m[v->alcance % n_alcances];
	const int n = est_orden(&v->aprs->est, ORD_DIST, 1, la, lo, ix);
	for (int i = 0; i < n; i++) {
		const estacion_t *e = &v->aprs->est.e[ix[i]];
		if (e->lat == APRS_NOPOS) continue;
		c.e[c.n].i = ix[i];
		situa(la, lo, e->lat, e->lon, alc, &c.e[c.n].x, &c.e[c.n].y, &c.e[c.n].m, &c.e[c.n].g);
		if (!dentro(c.e[c.n].x, c.e[c.n].y)) c.fuera++;
		c.n++;
	}
	c.sel = !c.n ? -1 : v->sel < c.n ? v->sel : c.n - 1;
	for (int i = 0; i < v->rastro->n; i++) situa(la, lo, v->rastro->p[i].la, v->rastro->p[i].lo, alc, &c.r[i].x, &c.r[i].y, &m, &g);
	c.nr = v->rastro->n;
	if (v->destino.hay) { situa(la, lo, v->destino.lat_e5, v->destino.lon_e5, alc, &c.dx, &c.dy, &c.dm, &c.dg); c.d = 1; }
	for (int i = 0; i < ndsc; i++) if (dsc_list[i].c.has_pos) { c.s[c.ns].dsc = 1; c.s[c.ns].grave = dsc_alarm(&dsc_list[i].c) != 0; situa(la, lo, dsc_list[i].c.lat_e5, dsc_list[i].c.lon_e5, alc, &c.s[c.ns].x, &c.s[c.ns].y, &m, &g); c.ns++; }
	for (int i = 0; i < nb406; i++) if (b406_list[i].m.has_pos) { c.s[c.ns].dsc = 0; c.s[c.ns].grave = b406_distress(&b406_list[i].m) != 0; situa(la, lo, b406_list[i].m.lat_e5, b406_list[i].m.lon_e5, alc, &c.s[c.ns].x, &c.s[c.ns].y, &m, &g); c.ns++; }
	nombres(v);
}
void mapa(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	if (l->y0 == 0) prepara(v);
	texto(l, &letra18, 6, 20, "MAP", t->texto);
	txt_t a = { "", 0 }, f = { "", 0 };
	lejos(&a, alcance_m[v->alcance % n_alcances]);
	insignia(l, t, 176, 23, 61, a.t, t->cian, 0);
	if (c.fuera) { num(&f, c.fuera, 1); mas(&f, " OUTSIDE"); texto(l, &letra12, 46, 26, f.t, t->tenue); }
	insignia(l, t, 126, 23, 47, v->rumbo_arriba ? "HDG-UP" : "N-UP", t->tenue, 0);
	caja(l, 3, 45, 234, 211, 6, t->panel, t->borde);
	if (!c.hay) { texto_c(l, &letra18, 120, 140, "WAITING FOR THE GPS", t->apagado); return; }

	aro(l, CX * 8, CY * 8, R * 8, 10, t->tborde); aro(l, CX * 8, CY * 8, R * 4, 8, t->borde);
	for (int g = 0; g < 360; g += 90) {
		int x0, y0, x1, y1;
		polar(CX * 8, CY * 8, R * 8, g - c.giro, &x0, &y0); polar(CX * 8, CY * 8, (R - 6) * 8, g - c.giro, &x1, &y1);
		linea(l, x0, y0, x1, y1, 12, g ? t->tenue : t->rojo);
	}
	int nx, ny;
	polar(CX * 8, CY * 8, (R - 14) * 8, -c.giro, &nx, &ny);
	texto_c(l, &letra15, nx / 8, ny / 8 - 9, "N", t->rojo);
	txt_t h = { "", 0 }; lejos(&h, alcance_m[v->alcance % n_alcances] / 2);
	texto_c(l, &letra12, CX, CY + R / 2 - 6, h.t, t->apagado);

	for (int i = 1; i < c.nr; i++) if (dentro(c.r[i].x, c.r[i].y) && dentro(c.r[i - 1].x, c.r[i - 1].y)) linea(l, c.r[i - 1].x * 8, c.r[i - 1].y * 8, c.r[i].x * 8, c.r[i].y * 8, 12, t->verde);
	if (c.d && dentro(c.dx, c.dy)) {
		const color_t k = v->aj->mob ? t->rojo : t->ambar;
		linea(l, CX * 8, CY * 8, c.dx * 8, c.dy * 8, 10, k);
		if (v->aj->mob) { aro(l, c.dx * 8, c.dy * 8, 64, 16, k); texto_c(l, &letra15, c.dx, c.dy + 8, "MOB", k); }
	}
	for (int i = c.n - 1; i >= -1; i--) {           /* la más lejana, debajo; la elegida, encima de todas */
		const int k = i < 0 ? c.sel : i;
		if (k < 0 || (i >= 0 && i == c.sel) || !dentro(c.e[k].x, c.e[k].y)) continue;
		const estacion_t *e = &v->aprs->est.e[c.e[k].i];
		const int x = c.e[k].x, y = c.e[k].y, em = e->fl & EST_EMERG;
		if (e->vel > 3 && e->rumbo >= 0) { int x1, y1; polar(x * 8, y * 8, 20 * 8, e->rumbo - c.giro, &x1, &y1); linea(l, x * 8, y * 8, x1, y1, 12, t->verde); }
		if (i < 0 || em) caja(l, x - 13, y - 13, 26, 26, 5, t->fondo, em ? t->rojo : t->cian);
		simbolo(l, t, x - 12, y - 12, e->sim_t, e->sim_c);
		if (c.e[k].nom) {
			const int yy = y + 13 > 243 ? y - 25 : y + 13;          /* abajo del todo, por encima */
			if (i < 0) rect(l, c.tx[k] - 1, yy, texto_ancho(&letra12, e->call) + 2, 11, t->panel);
			texto(l, &letra12, c.tx[k], yy - 2, e->call, em ? t->rojo : i < 0 ? t->cian : t->tenue);
		}
	}
	for (int i = 0; i < c.ns; i++) if (dentro(c.s[i].x, c.s[i].y)) {
		const color_t k = c.s[i].grave ? t->rojo : t->cian;
		aro(l, c.s[i].x * 8, c.s[i].y * 8, 68, 18, k); aro(l, c.s[i].x * 8, c.s[i].y * 8, 24, 24, k);
		texto_c(l, &letra12, c.s[i].x, c.s[i].y + 9, c.s[i].dsc ? "DSC" : "406", k);
	}
	/* nosotros: hacia dónde vamos, o un punto si estamos parados */
	if (gps.hdg_live && !v->aprs->bcn.cfg.a_mano) {
		int p[6];
		const int g = (gps.hdg10 + 5) / 10 - c.giro;
		polar(CX * 8, CY * 8, 80, g, &p[0], &p[1]); polar(CX * 8, CY * 8, 64, g + 145, &p[2], &p[3]); polar(CX * 8, CY * 8, 64, g - 145, &p[4], &p[5]);
		triangulo(l, p[0], p[1], p[2], p[3], p[4], p[5], t->verde);
	} else aro(l, CX * 8, CY * 8, 34, 34, t->verde);

	caja(l, 3, 259, 234, 24, 6, t->tecla, t->tborde);
	if (v->aj->mob && c.d) {        /* con un hombre al agua, lo que importa es dónde está */
		txt_t b = { "", 0 };
		lejos(&b, c.dm); mas(&b, "  "); num(&b, c.dg, 3); mas(&b, "\xB0");
		texto(l, &letra18, 10, 260, "MOB", t->rojo);
		texto_d(l, &mono13, 231, 264, b.t, t->rojo);
		return;
	}
	if (c.sel < 0) { texto_c(l, &letra15, 120, 262, "NO STATIONS WITH POSITION", t->apagado); return; }
	const estacion_t *e = &v->aprs->est.e[c.e[c.sel].i];
	txt_t d = { "", 0 }, q = { "", 0 };
	lejos(&d, c.e[c.sel].m); mas(&d, "  "); num(&d, c.e[c.sel].g, 3); mas(&d, "\xB0");
	edad(&q, v->aprs->s - e->oida_s);
	texto(l, &letra15, 10, 262, e->call, t->cian);
	texto_c(l, &mono13, 142, 264, d.t, t->texto);
	texto_d(l, &letra12, 231, 264, q.t, t->tenue);
}
