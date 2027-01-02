/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Menú F, ajustes, búsqueda, altitud y acerca de */
#include <string.h>
#include "asl.h"
#include "gps.h"
#include "piezas.h"
/* La versión la pone radio/Makefile, la misma que dice el cable. Sin ella (simulador), esta */
#ifndef VERSION_FW
#define VERSION_FW "PC"
#endif

static const char *pie(const vista_t *v, int f, txt_t *o)       /* la segunda línea de cada tecla del menú F */
{
	const canal_t *c = &v->vfo->l[v->vfo->activo].c;
	static const char *const bm[N_BCN] = { "OFF", "FIXED", "SMART", "SLOT" }, *const tm[N_TEMAS] = { "DARK", "LIGHT", "NIGHT" }, *const mo[N_MODOS] = { "FM", "AM", "LSB", "USB", "CW", "APRS", "WFM" };
	if (!fn_hecha(f)) return "SOON";
	switch (f) {
	case FN_BCN: mas(o, v->tx_abierta ? "TX NOW" : "TX LOCKED"); break;
	case FN_MSG: { const int k = msj_sin_leer(&v->aprs->msj, 0); num(o, k ? k : v->aprs->msj.n, 1); mas(o, k ? " NEW" : " MSGS"); break; }
	case FN_SLIST: num(o, v->aprs->est.n, 1); mas(o, " HEARD"); break;
	case FN_WX: { int k = 0; for (int i = 0; i < v->aprs->est.n; i++) k += est_wx(&v->aprs->est.e[i]); num(o, k, 1); mas(o, " HEARD"); break; }
	case FN_BEACON: mas(o, bm[v->aj->bcn.modo % N_BCN]); break;
	case FN_WRITE: mas(o, "MESSAGE"); break;
	case FN_GOTO: mas(o, v->destino.hay ? v->destino.nombre : "NOWHERE"); break;
	case FN_AB: mas(o, v->vfo->activo ? "NOW B" : "NOW A"); break;
	case FN_BAND: { const int b = banda_de(c->hz); mas(o, b < 0 ? "GEN" : banda(b)->nombre); break; }
	case FN_MODE: mas(o, mo[c->modo % N_MODOS]); break;
	case FN_VFOMR: mas(o, v->vfo->l[v->vfo->activo].mr ? "NOW MR" : "NOW VFO"); break;
	case FN_STEP: case FN_TONE: case FN_OFFSET: {
		const int id = f == FN_STEP ? AJ_PASO : f == FN_TONE ? AJ_TONO : AJ_DESPL;
		char b[20];
		for (int i = 0; i < n_ajustes; i++) if (ajuste[i].id == id) { aj_valor(v->aj, c, &ajuste[i], b, sizeof b); mas(o, b); }
		break;
	}
	case FN_MAP: { uint32_t a = alcance_m[v->alcance % n_alcances]; lejos(o, a); break; }
	case FN_MOB: mas(o, v->aj->mob ? "ACTIVE" : "MARK HERE"); break;
	case FN_SAT: num(o, nsats, 1); mas(o, " SATS"); break;
	case FN_DSC: num(o, ndsc, 1); mas(o, " CALLS"); break;
	case FN_EPIRB: num(o, nb406, 1); mas(o, " HEARD"); break;
	case FN_SAME: num(o, v->n_same, 1); mas(o, " ALERTS"); break;
	case FN_WATCH: { int k = 0; for (int i = 0; i < N_GUARDIAS; i++) k += v->aj->guardia >> i & 1; if (k) { num(o, k, 1); mas(o, " ON"); } else mas(o, "OFF"); break; }
	case FN_FM: mas(o, "87.5-108"); break;
	case FN_AIR: mas(o, "118-137"); break;
	case FN_MARINE: mas(o, "CH 16"); break;
	case FN_COMPASS: mas(o, gps.hdg_conf ? rosa((gps.hdg10 + 5) / 10 % 360) : "GPS"); break;
	case FN_GPS: if (gps.fix) { num(o, gps.used, 1); mas(o, " SATS"); } else mas(o, "NO FIX"); break;
	case FN_ALT: if (gps.fix && gps.alt_ok) { num(o, gps.alt_dm / 10, 1); mas(o, " m"); } else mas(o, "---"); break;
	case FN_CLOCK: if (gps.tod_ok) { hms(o, gps.hour, gps.minute, -1); mas(o, "z"); } else mas(o, "--:--"); break;
	case FN_NUP: mas(o, v->rumbo_arriba ? "HDG-UP" : "N-UP"); break;
	case FN_THEME: mas(o, tm[v->tema % N_TEMAS]); break;
	case FN_LOCK: mas(o, "HOLD *"); break;
	case FN_SEARCH: mas(o, "SETTINGS"); break;
	case FN_SETTINGS: num(o, n_ajustes, 1); mas(o, " ITEMS"); break;
	case FN_SETAPRS: mas(o, "APRS"); break;
	case FN_KEYS: mas(o, "ASSIGN"); break;
	case FN_ASL: mas(o, "NODE DTMF"); break;
	case FN_ACARS: num(o, v->n_acars, 1); mas(o, " HEARD"); break;
	case FN_ABOUT: { char ver[8]; int n = 0; while (n < 7 && VERSION_FW[n] && VERSION_FW[n] != '-') { ver[n] = VERSION_FW[n]; n++; } ver[n] = 0; mas(o, ver); break; }      /* sin el commit: no cabe */
	default: break;
	}
	return o->t;
}
void menu_f(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const uint8_t w[4] = { 52, 58, 46, 72 };
	static const char k[] = "123456789*0#";
	int x = 3;
	for (int i = 0; i < 4; i++) {
		const int act = i == v->fpag % 4;
		caja(l, x, 22, w[i], 20, 9, act ? t->cian : t->fondo, act ? t->cian : t->tborde);
		texto_c(l, &letra15, x + w[i] / 2, 23, fn_titulo[i], act ? t->fondo : t->tenue);
		x += w[i] + 2;
	}
	/* cada función, en el sitio de su tecla */
	for (int i = 0; i < 12; i++) {
		const int f = fn_pagina[v->fpag % 4][i], hecha = fn_hecha(f), px = 3 + i % 3 * 79, y = 45 + i / 3 * 60;
		if (y >= l->y0 + FRANJA || y + 58 <= l->y0) continue;
		const char c[2] = { k[i], 0 };
		if (!f) { caja(l, px, y, 76, 57, 6, t->fondo, t->borde); texto(l, &mono13, px + 6, y + 2, c, t->apagado); continue; }
		txt_t o = { "", 0 };
		const char *p = pie(v, f, &o);
		caja(l, px, y, 76, 57, 6, hecha ? t->tecla : t->panel, v->asigna == f ? t->ambar : hecha ? t->tborde : t->borde);
		texto(l, &mono13, px + 6, y + 2, c, hecha ? t->cian : t->apagado);
		texto_c(l, &letra18, px + 38, y + 14, fn_nombre[f], hecha ? t->texto : t->apagado);
		const fuente_t *fp = letra_que_cabe(p, 70);
		if (texto_ancho(fp, p) <= 70) texto_c(l, fp, px + 38, y + (fp == &letra15 ? 35 : 38), p, hecha ? t->verde : t->apagado);
		else texto_corta(l, &letra12, px + 4, y + 38, 70, p, t->verde);
	}
	if (v->asigna) {
		caja(l, 17, 128, 206, 62, 8, t->tecla, t->ambar);
		txt_t q = { "", 0 }; mas(&q, "ASSIGN "); mas(&q, fn_nombre[v->asigna]);
		texto_c(l, &letra18, 120, 133, q.t, t->ambar);
		texto_c(l, &letra15, 120, 162, "PRESS 1 TO 4  \xB7  BACK CANCELS", t->texto);
	}
}

/* ---- ajustes ---- */
void ajustes_grupos(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const int n = N_GRUPOS + 1, sel = v->sel < n ? v->sel : n - 1, a = primera(sel, n, 6);
	texto(l, &letra18, 6, 20, "SETTINGS", t->texto);
	{ txt_t k = { "", 0 }; num(&k, n_ajustes, 1); mas(&k, " IN "); num(&k, N_GRUPOS, 1); mas(&k, " GROUPS"); texto_d(l, &mono13, 234, 25, k.t, t->tenue); }
	for (int i = a; i < n && i < a + 6; i++) {
		const int y = 45 + (i - a) * 40, act = i == sel;
		uint8_t ix[64];
		if (y >= l->y0 + FRANJA || y + 38 <= l->y0) continue;
		caja(l, 3, y, 233, 38, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		if (!i) {
			texto(l, &letra15, 12, y, "SEARCH", t->cian);
			texto(l, &letra15, 12, y + 18, "Type the name on the keypad", t->tenue);
			continue;
		}
		txt_t k = { "", 0 }; num(&k, aj_en_grupo(i - 1, ix, 64), 1);
		texto(l, &letra15, 12, y, aj_grupo[i - 1], t->texto);
		texto(l, letra_que_cabe(aj_grupo_que[i - 1], 196), 12, y + 18, aj_grupo_que[i - 1], t->tenue);
		texto_d(l, &mono18, 228, y + 8, k.t, t->tenue);
	}
	barra(l, t, n, 6, a);
}
void ajustes_lista(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const int b = v->cual == P_BUSCA;
	const canal_t *c = &v->vfo->l[v->vfo->activo].c;
	uint8_t ix[64];
	const int n = b ? aj_busca(v->busca, ix, 64) : aj_en_grupo(v->grupo % N_GRUPOS, ix, 64);
	if (b) {
		texto(l, &letra18, 6, 20, "SEARCH", t->texto);
		caja(l, 66, 22, 171, 20, 6, t->panel, t->cian);
		txt_t q = { "", 0 }; mas(&q, v->busca); mas(&q, "_");
		texto(l, &mono18, 74, 21, q.t, t->ambar);
		if (v->busca[0]) { txt_t k = { "", 0 }; num(&k, n, 1); texto_d(l, &letra15, 231, 23, k.t, t->tenue); }
	} else {
		texto(l, &letra18, 6, 20, aj_grupo[v->grupo % N_GRUPOS], t->texto);
		if (n && aj_del_canal(ajuste[ix[v->sel < n ? v->sel : n - 1]].id)) { char f[12]; vfo_texto(c->hz, f); txt_t k = { "", 0 }; mas(&k, v->vfo->activo ? "VFO B  " : "VFO A  "); mas(&k, f); texto_d(l, &mono13, 234, 25, k.t, t->tenue); }
	}
	if (b && !n) {
		texto_c(l, &letra15, 120, 110, v->busca[0] ? "NOTHING FOUND" : "ONE KEY PER LETTER", t->tenue);
		if (!v->busca[0]) { texto_c(l, &mono18, 120, 136, "8 4 3 6", t->cian); texto_c(l, &letra15, 120, 160, "FINDS THEME", t->tenue); }
		return;
	}
	const int sel = v->sel < n ? v->sel : n - 1, a = primera(sel, n, 6);
	for (int i = a; i < n && i < a + 6; i++) {
		const ajuste_t *j = &ajuste[ix[i]];
		const int y = 45 + (i - a) * 36, act = i == sel, e = act && v->edita;
		if (y >= l->y0 + FRANJA || y + 34 <= l->y0) continue;
		char o[48];
		aj_valor(v->aj, c, j, o, sizeof o);
		caja(l, 3, y, 233, 34, 6, act ? t->tecla : t->panel, e ? t->ambar : act ? t->cian : t->borde);
		texto(l, &letra15, 10, y + 6, j->nombre, t->texto);
		if (j->tipo == AJ_ACCION) { triangulo(l, 227 * 8, (y + 17) * 8, 219 * 8, (y + 12) * 8, 219 * 8, (y + 22) * 8, t->tenue); continue; }
		const int max = 208 - texto_ancho(&letra15, j->nombre), w = texto_ancho(&letra15, o);
		const color_t k = e ? t->ambar : t->cian;
		if (e) {        /* subir y bajar lo cambian */
			triangulo(l, 224 * 8, (y + 7) * 8, 219 * 8, (y + 14) * 8, 229 * 8, (y + 14) * 8, k);
			triangulo(l, 224 * 8, (y + 27) * 8, 219 * 8, (y + 20) * 8, 229 * 8, (y + 20) * 8, k);
			if (w <= max) texto_d(l, &letra15, 214, y + 6, o, k); else texto_corta(l, &letra15, 214 - max, y + 6, max, o, k);
		} else if (w <= max) texto_d(l, &letra15, 229, y + 6, o, k);
		else texto_corta(l, &letra15, 229 - max, y + 6, max, o, k);
	}
	barra(l, t, n, 6, a);
	caja(l, 3, 262, 234, 21, 6, t->fondo, t->borde);
	const char *ay = v->edita ? "UP/DOWN \xB7 OK KEEPS \xB7 BACK UNDOES" : ajuste[ix[sel]].ayuda;
	const fuente_t *fa = letra_que_cabe(ay, 222);
	texto_corta(l, fa, 9, fa == &letra15 ? 263 : 265, 222, ay, v->edita ? t->ambar : t->tenue);
}

/* ---- altitud ---- */
void altitud(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const altura_t *a = v->alt;
	pestanas(l, t, 2);
	caja(l, 3, 45, 234, 66, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 47, "ALTITUDE (GPS, SEA LEVEL)", t->tenue);
	txt_t h = { "", 0 }, r = { "", 0 }, x = { "", 0 }, n = { "", 0 };
	const int hay = gps.fix && gps.alt_ok;
	if (hay) num(&h, (gps.alt_dm + (gps.alt_dm < 0 ? -5 : 5)) / 10, 1); else mas(&h, "---");
	texto_d(l, &num42, 168, 58, hay ? h.t : "---", hay ? t->texto : t->apagado);
	texto(l, &letra18, 174, 84, "m", t->tenue);
	int q;
	if (altura_ritmo(a, &q)) { if (q > 0) mas(&r, "+"); num(&r, q, 1); mas(&r, " m/min"); } else mas(&r, "---");
	if (a->max != ALT_NADA) { num(&x, a->max / 2, 1); mas(&x, " m"); num(&n, a->min / 2, 1); mas(&n, " m"); } else { mas(&x, "---"); mas(&n, "---"); }

	caja(l, 3, 114, 234, 90, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 116, "LAST 10 MINUTES", t->tenue);
	int lo = 32767, hi = -32767;
	for (int i = 0; i < a->n; i++) if (a->v[i] != ALT_NADA) { if (a->v[i] < lo) lo = a->v[i]; if (a->v[i] > hi) hi = a->v[i]; }
	if (hi < lo) texto_c(l, &letra15, 120, 150, "NO DATA YET", t->apagado);
	else {
		const int m = (hi + lo) / 2, d = hi - lo < 40 ? 20 : (hi - lo) / 2 + 1;         /* 20 m como mínimo: el GPS baila unos pocos */
		for (int g = 0; g < 3; g++) rect(l, 40, 136 + g * 30, 190, 1, t->borde);
		txt_t s1 = { "", 0 }, s2 = { "", 0 };
		num(&s1, (m + d) / 2, 1); num(&s2, (m - d) / 2, 1);
		texto_d(l, &letra12, 36, 129, s1.t, t->tenue); texto_d(l, &letra12, 36, 189, s2.t, t->tenue);
		int px = 0, py = 0, ant = 0;
		for (int i = 0; i < a->n; i++) {
			if (a->v[i] == ALT_NADA) { ant = 0; continue; }
			const int gx = (230 - (a->n - 1 - i) * 190 / (N_ALT - 1)) * 8, gy = 166 * 8 - (a->v[i] - m) * 240 / d;
			if (ant) linea(l, px, py, gx, gy, 14, t->verde); else aro(l, gx, gy, 10, 10, t->verde);
			px = gx; py = gy; ant = 1;
		}
	}
	dato(l, t, 3, 207, 116, "CLIMB", r.t, t->texto);
	dato(l, t, 121, 207, 116, "MAX", x.t, t->texto);
	dato(l, t, 3, 246, 116, "MIN", n.t, t->texto);
	txt_t e = { "", 0 }; const int er = gps_error_m();
	if (gps.fix && er) { mas(&e, "+/-"); num(&e, er * 3 / 2, 1); mas(&e, " m"); } else mas(&e, "---");
	dato(l, t, 121, 246, 116, "ERROR", e.t, t->tenue);
}

void acerca(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	(void)v;
	texto(l, &letra18, 6, 20, "ABOUT", t->texto);
	caja(l, 3, 45, 234, 92, 6, t->panel, t->verde);
	texto_c(l, &letra18, 120, 51, "RT-880G", t->verde);
	texto_c(l, texto_ancho(&mono18, VERSION_FW) <= 224 ? &mono18 : &mono13, 120, 72, VERSION_FW, t->texto);
	texto_c(l, &letra15, 120, 96, "(C) 2026 Manuel - EA7JRS", t->texto);
	texto_c(l, &letra12, 120, 116, "GPL-3.0-or-later. No warranty.", t->tenue);
	caja(l, 3, 140, 234, 104, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 142, "WITH WORK BY", t->tenue);
	parrafo(l, &letra15, 10, 157, 220, 17, 5, "WAVE-X+ and Dire Wolf (GPL). APRS symbols: OH7LZB and others. Fonts: Barlow and Share Tech Mono (OFL).", t->texto);
	caja(l, 3, 247, 234, 36, 6, t->panel, t->borde);
	texto_c(l, &letra12, 120, 249, "SOURCE CODE", t->tenue);
	texto_c(l, &letra15, 120, 261, "github.com/EA7JRS/RT-880G", t->cian);
}

/* AllStarLink: las órdenes de un nodo, en DTMF (las reglas, de WAVE-X+: asl.h). Arriba la orden; abajo el nodo y lo
 * que saldría al aire. Con la emisión cerrada no sale nada: se ve lo que se mandaría */
void allstar(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const que[ASL_NACT] = { "Link", "Monitor (listen only)", "Unlink", "Status: what is linked", "Time", "Unlink all" };
	char cmd[12];
	txt_t o;
	texto(l, &letra18, 6, 20, "ALLSTARLINK", t->texto);
	caja(l, 3, 45, 234, 118, 6, t->panel, t->borde);
	for (int i = 0; i < ASL_NACT; i++) {
		const int y = 49 + i * 19, es = i == v->asl.act;
		if (es) caja(l, 6, y - 1, 228, 19, 4, t->cian, t->cian);
		texto(l, &letra15, 12, y, que[i], es ? t->fondo : t->texto);
	}
	caja(l, 3, 166, 234, 60, 6, t->panel, asl_needs_node(v->asl.act) ? t->verde : t->borde);
	texto(l, &letra12, 10, 168, "NODE", t->tenue);
	o.n = 0; o.t[0] = 0;
	if (v->asl.nodo) num(&o, (int32_t)v->asl.nodo, 1); else mas(&o, asl_needs_node(v->asl.act) ? "type the number" : "not needed");
	texto(l, v->asl.nodo ? &mono18 : &letra15, 10, 182, o.t, v->asl.nodo && asl_needs_node(v->asl.act) ? t->texto : t->tenue);
	texto(l, &letra12, 10, 206, "DTMF", t->tenue);
	texto(l, &mono13, 50, 205, asl_cmd(v->asl.act, v->asl.nodo, 0, cmd) ? cmd : "-", t->ambar);
	caja(l, 3, 229, 234, 54, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 231, "LAST NODES   * #", t->tenue);
	o.n = 0; o.t[0] = 0;
	for (int i = 0; i < 3 && v->asl.mem && asl_recent_get(v->asl.mem, i); i++) { if (i) mas(&o, "  "); num(&o, (int32_t)asl_recent_get(v->asl.mem, i), 1); }
	texto(l, &letra15, 10, 245, o.n ? o.t : "none yet", o.n ? t->texto : t->tenue);
	texto(l, &letra12, 10, 265, v->tx_abierta ? "OK sends it on this frequency" : "TX LOCKED: OK only shows it", v->tx_abierta ? t->tenue : t->ambar);
}

/* DIAG: las medidas del receptor y el estado de la radio, sin cable ni PC */
static void renglon(lienzo_t *l, const tema_t *t, int y, const char *n, const char *v, color_t c)
{
	texto(l, &letra15, 10, y, n, t->tenue);
	texto_d(l, &letra15, 230, y, v, c);
}
void diagnostico(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const diag_t *d = &v->diag;
	const canal_t *c = &v->vfo->l[v->vfo->activo].c;
	const int fm = d->rec == 2, lin = c->modo == M_AM || c->modo == M_USB || c->modo == M_LSB || c->modo == M_CW;
	static const char *const arr[] = { "?", "POWER ON", "HANG: RESTARTED", "PROGRAM" };
	txt_t o;
	texto(l, &letra18, 6, 20, "DIAG", t->texto);
	caja(l, 3, 45, 234, 122, 6, t->panel, d->hay && v->abierto ? t->verde : t->borde);
	o.n = 0; o.t[0] = 0; mas(&o, d->rec == 1 ? "BK4819  " : fm ? "SI4732  " : "NO RECEIVER"); if (d->rec) deci(&o, (int32_t)(c->hz / 100), 4);
	renglon(l, t, 49, "RECEIVER", o.t, t->verde);
	o.n = 0; o.t[0] = 0; if (d->rec) { num(&o, fm ? v->dbm : d->dbm, 1); mas(&o, " dBm"); } else mas(&o, "-");
	renglon(l, t, 68, "SIGNAL", o.t, t->texto);
	o.n = 0; o.t[0] = 0; if (fm) { mas(&o, "SNR "); num(&o, d->snr, 1); } else if (d->rec) { num(&o, d->ruido, 1); mas(&o, "  GL "); num(&o, d->glitch, 1); mas(&o, "  SNR "); num(&o, d->snr, 1); } else mas(&o, "-");
	renglon(l, t, 87, "NOISE", o.t, t->texto);
	/* en FM, el SINAD con un tono de 1 kHz de un generador; en AM, banda lateral y CW, la ganancia puesta */
	o.n = 0; o.t[0] = 0;
	if (d->rec == 1 && lin) { num(&o, d->ganancia, 1); mas(&o, " dB"); }
	else if (d->rec == 1 && d->hay_sinad) { deci(&o, d->sinad10, 1); mas(&o, " dB  PSOF "); deci(&o, d->psof10, 1); }
	else mas(&o, d->rec == 1 ? "NO 1 kHz TONE" : "-");
	renglon(l, t, 106, d->rec == 1 && !lin ? "SINAD" : "GAIN", o.t, t->texto);
	o.n = 0; o.t[0] = 0; if (d->rec == 1 && d->vacio) { num(&o, d->vacio, 1); mas(&o, " dBm"); } else mas(&o, "-");
	renglon(l, t, 125, "QUIET", o.t, t->texto);
	o.n = 0; o.t[0] = 0; num(&o, d->sql, 1); mas(&o, v->abierto ? "  OPEN" : "  SHUT");
	renglon(l, t, 144, "SQUELCH", o.t, v->abierto ? t->verde : t->texto);
	caja(l, 3, 170, 234, 114, 6, t->panel, t->borde);
	if (!d->hay) { texto_c(l, &letra15, 120, 219, "NO RADIO DATA", t->tenue); return; }
	o.n = 0; o.t[0] = 0; deci(&o, d->pila_dv, 1); mas(&o, " V  "); num(&o, v->bateria, 1); mas(&o, " %");
	renglon(l, t, 174, "BATTERY", o.t, t->texto);
	o.n = 0; o.t[0] = 0; mas(&o, d->reloj120 ? "120 MHz" : "8 MHz: NO PLL"); if (d->hick) { mas(&o, "  "); num(&o, d->hick_ppm, 1); mas(&o, " ppm"); }
	renglon(l, t, 192, "CLOCK", o.t, d->reloj120 ? t->texto : t->rojo);
	renglon(l, t, 210, "GPS", d->gps ? "ANSWERS" : "NO ANSWER", d->gps ? t->texto : t->ambar);
	renglon(l, t, 228, "SAVING", d->guarda ? "YES" : "NO", d->guarda ? t->texto : t->rojo);
	o.n = 0; o.t[0] = 0; num(&o, d->libre, 1); mas(&o, " BYTES");
	renglon(l, t, 246, "FREE STACK", o.t, d->libre >= 512 ? t->texto : t->rojo);
	o.n = 0; o.t[0] = 0; mas(&o, arr[d->arranque & 3]); mas(&o, "  "); hms(&o, (int)(d->s / 3600), (int)(d->s / 60 % 60), (int)(d->s % 60));
	renglon(l, t, 264, "START", o.t, d->arranque == ARR_CUELGUE ? t->rojo : t->texto);
}
