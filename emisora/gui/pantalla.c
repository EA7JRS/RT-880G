/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "pantalla.h"
#include "canal_aire.h"
#include "ibp.h"
#include "piezas.h"
#include <string.h>
#include "ax25.h"
#include "fmath.h"
#include "fuentes.h"
#include "geo.h"
#include "gps.h"
#include "smeter.h"

/* Los colores de la app (Theme.kt), y uno de noche que no estropea la vista a oscuras */
static const tema_t temas[N_TEMAS] = {
	{ RGB(0x131A22), RGB(0x18222D), RGB(0x263443), RGB(0x1E2A36), RGB(0x2E3E4F), RGB(0x3CE68A), RGB(0x28B5E1), RGB(0xFFB347), RGB(0xFF6B6B),
	  RGB(0xF4F8FB), RGB(0xBCCAD6), RGB(0x647A90), RGB(0x142230), 0 },
	{ RGB(0xF2F5F8), RGB(0xFFFFFF), RGB(0xD3DCE5), RGB(0xE7EDF3), RGB(0xC0CCD8), RGB(0x0B9A52), RGB(0x0779AB), RGB(0xB86200), RGB(0xD32F2F),
	  RGB(0x0C161F), RGB(0x3C4A57), RGB(0x8896A4), RGB(0xE6F2F9), 0 },
	{ RGB(0x0A0000), RGB(0x160404), RGB(0x380A0A), RGB(0x1E0505), RGB(0x481010), RGB(0xD83030), RGB(0xB02828), RGB(0xE05018), RGB(0xFF2010),
	  RGB(0xE04038), RGB(0x982824), RGB(0x501414), RGB(0x1A0606), 1 },
};
static const color_t escala[S_SEGMENTOS] = {   /* la escala de la app: azul verdoso, verde, amarillo, naranja y rojo */
	RGB(0x4FC3E0), RGB(0x52D4C0), RGB(0x5BDFA0), RGB(0x72E688), RGB(0x96EA74), RGB(0xD4E650), RGB(0xF2DE3E), RGB(0xFFCF33), RGB(0xFF9A2E),
	RGB(0xFF5A3C), RGB(0xFF4636), RGB(0xFF3A33), RGB(0xFF3030), RGB(0xFF2A2A), RGB(0xFF2424) };
static const char *const modos[N_MODOS] = { "FM", "AM", "LSB", "USB", "CW", "APRS", "WFM" };

/* ---- textos ---- */
void mas(txt_t *o, const char *s) { while (*s && o->n < (int)sizeof o->t - 1) o->t[o->n++] = *s++; o->t[o->n] = 0; }
void num(txt_t *o, int32_t v, int cifras)
{
	char b[12]; int k = 0;
	uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
	if (v < 0) mas(o, "-");
	do b[k++] = (char)('0' + u % 10); while ((u /= 10) && k < 11);
	while (k < cifras) b[k++] = '0';
	while (k) { char c[2] = { b[--k], 0 }; mas(o, c); }
}
void deci(txt_t *o, int32_t v, int dec)          /* v x 10^dec */
{
	int32_t e = 1;
	for (int i = 0; i < dec; i++) e *= 10;
	if (v < 0) { mas(o, "-"); v = -v; }
	num(o, v / e, 1);
	if (dec) { mas(o, "."); num(o, v % e, dec); }
}
void hms(txt_t *o, int h, int m, int s) { num(o, h, 2); mas(o, ":"); num(o, m, 2); if (s >= 0) { mas(o, ":"); num(o, s, 2); } }
const char *rosa(int g)
{
	static const char *const n[16] = { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW" };
	return n[((g * 4 + 45) / 90) & 15];
}
void coordenada(txt_t *o, int32_t e5, char mas_, char menos, int cifras)         /* 36 31.872 N */
{
	const uint32_t v = (uint32_t)(e5 < 0 ? -e5 : e5), m = (v % 100000u) * 60u + 50u;
	num(o, (int32_t)(v / 100000u), cifras); mas(o, "\xB0");
	num(o, (int32_t)(m / 100000u), 2); mas(o, "."); num(o, (int32_t)(m % 100000u / 100u), 3);
	const char c[2] = { e5 < 0 ? menos : mas_, 0 };
	mas(o, "'"); mas(o, c);
}

/* ---- piezas ---- */
static color_t color_hora(const tema_t *t) { return baliza_hora_vale() ? t->verde : gps.tod_ok ? t->ambar : t->apagado; }

/* La pila de la cabecera: el relleno con los colores de la batería del tracker APRS LoRa+ y de WAVE-X+ (DM-32): verde
 * desde el 50 %, amarillo del 30 al 50, naranja del 15 al 30 y rojo por debajo. De noche, los del tema. */
static color_t color_bateria(const tema_t *t, int pc)
{
	if (t->noche) return pc >= 30 ? t->ambar : t->rojo;
	return pc >= 50 ? t->verde : pc >= 30 ? RGB(0xFFD60A) : pc >= 15 ? RGB(0xFF9F0A) : t->rojo;
}

static void estado(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	/* la hora local, HH:MM (huso de los ajustes; la UTC con segundos está en la pantalla del reloj), con los dos puntos
	 * más juntos que en la letra de ancho fijo */
	const color_t ch = color_hora(t);
	if (gps.tod_ok) {
		txt_t hh = { "", 0 }, mm = { "", 0 };
		num(&hh, ((gps.hour + v->huso) % 24 + 24) % 24, 2); num(&mm, gps.minute, 2);
		const int x = texto(l, &mono13, 5, 3, hh.t, ch) - 2;
		texto(l, &mono13, texto(l, &mono13, x, 3, ":", ch) - 2, 3, mm.t, ch);
	} else texto(l, &mono13, 5, 3, "--:--", ch);
	if (v->tx_abierta) texto(l, &letra15, 112, 0, "TX OK", t->tenue);
	else { caja(l, 96, 1, 68, 17, 4, t->fondo, t->rojo); texto_c(l, &letra15, 130, 0, "TX LOCKED", t->rojo); }
	if (v->bloqueo) { caja(l, 84, 7, 10, 8, 2, t->ambar, t->ambar); aro(l, 89 * 8, 7 * 8, 28, 10, t->ambar); }
	/* el GPS, junto a la pila: el tipo de fijo como en las demás radios. 3D o 2D por la GSA; FIX si hay posición y el
	 * receptor no dice de qué tipo; -- sin posición */
	const color_t cg = gps.fix ? gps_good() ? t->verde : t->ambar : t->apagado;
	texto_d(l, &letra15, 203, 0, !gps.fix ? "--" : gps.mode == 3 ? "3D" : gps.mode == 2 ? "2D" : "FIX", cg);
	/* la pila, sin el número: contorno tenue y relleno del color de la carga */
	const int pc = v->bateria > 100 ? 100 : v->bateria;
	caja(l, 207, 3, 26, 13, 3, t->fondo, t->tenue); rect(l, 233, 7, 2, 5, t->tenue);
	const int w = 22 * pc / 100;
	rect(l, 209, 5, w < 2 ? 2 : w, 9, color_bateria(t, pc));
}
void smetro(lienzo_t *l, const vista_t *v, const tema_t *t, int x, int y)
{
	const smeter_t m = smeter_de(v->dbm, v->vfo->l[v->vfo->activo].c.hz);
	int px = x;
	for (int i = 1; i <= S_SEGMENTOS; i++) {
		const int w = i <= 9 ? 10 : 9, h = i <= 9 ? 9 : 12;
		const color_t c = v->tema == TEMA_NOCHE ? i <= 9 ? t->ambar : t->rojo : escala[i - 1];
		rect(l, px, y + 12 - h, w, h, i <= m.segmentos ? c : mezcla(c, t->panel, 3));
		px += w + 1;
		if (i == 9) { rect(l, px + 1, y - 1, 2, 14, t->tenue); px += 5; }
	}
	static const struct { const char *s; int i; } r[] = { { "1", 0 }, { "3", 2 }, { "5", 4 }, { "7", 6 }, { "9", 8 } };
	for (int i = 0; i < 5; i++) texto(l, &letra12, x + r[i].i * 11 + 2, y + 12, r[i].s, t->tenue);
	texto(l, &letra12, x + 113, y + 12, "+20", t->tenue); texto(l, &letra12, x + 133, y + 12, "+40", t->tenue); texto(l, &letra12, x + 153, y + 12, "+60", t->tenue);
	texto_d(l, &mono18, 234, y - 4, m.texto, m.segmentos > 9 ? t->rojo : t->texto);
	txt_t d = { "", 0 }; num(&d, v->dbm, 1); mas(&d, " dBm");
	texto_d(l, &letra15, 234, y + 11, d.t, t->tenue);
}
void insignia(lienzo_t *l, const tema_t *t, int x, int y, int w, const char *s, color_t c, int llena)
{
	caja(l, x, y, w, 17, 4, llena ? c : t->tecla, c);
	texto_c(l, &letra12, x + w / 2, y + 1, s, llena ? t->fondo : c);
}
/* Lo de abajo de la franja: las dos partes con la letra de 15 si caben; si no, con la de 12 */
static void pie_franja(lienzo_t *l, const tema_t *t, int y, const char *iz, const char *de, color_t c)
{
	const fuente_t *f = texto_ancho(&letra15, iz) + texto_ancho(&letra15, de) <= 211 ? &letra15 : &letra12;
	const int yy = y + (f == &letra15 ? 72 : 75);
	texto(l, f, 14, yy, iz, t->tenue);
	texto_d(l, f, 231, yy, de, c);
}
static void franja(lienzo_t *l, const vista_t *v, const tema_t *t, int i, int y)
{
	const lado_t *a = &v->vfo->l[i];
	const canal_t *c = &a->c;
	const int act = v->vfo->activo == i, b = banda_de(c->hz);
	const color_t k = i ? t->cian : t->verde, fo = i ? t->panelb : t->panel;
	const int h = act ? 94 : 50;
	caja(l, 3, y, 234, h, 6, fo, act ? k : t->borde);
	rect(l, 4, y + 7, 3, h - 14, k);
	insignia(l, t, 12, y + 5, 18, i ? "B" : "A", k, act);
	txt_t n = { "", 0 };
	if (a->mr) { mas(&n, "M"); num(&n, a->mem + 1, 3); mas(&n, " "); mas(&n, v->vfo->mem[a->mem].nombre); }
	else { mas(&n, "VFO \xB7 "); mas(&n, b >= 0 ? banda(b)->nombre : "GEN"); }
	if (receptor_de(c->hz, (modo_t)c->modo) == RX_SI4732) mas(&n, " \xB7 ANT 2");          /* onda corta y FM comercial entran por la otra toma */
	texto(l, &letra15, 36, y + 4, n.t, t->texto);
	texto_d(l, &letra15, 231, y + 4, modos[c->modo], act ? k : t->tenue);
	char f[12];
	if (act && v->vfo->n_tecleo) { txt_t e = { "", 0 }; mas(&e, v->vfo->tecleo); mas(&e, "-"); texto_d(l, &num42, 212, y + 24, e.t, t->ambar); }
	else {
		vfo_texto(c->hz, f);
		texto_d(l, act ? &num42 : &num28, 212, act ? y + 24 : y + 19, f, act ? t->texto : t->tenue);
		const int fino = act && vfo_fino(c);    /* las decenas de Hz, en pequeño y sobre la misma línea */
		if (fino) { const char d[2] = { (char)('0' + c->hz / 10u % 10u), 0 }; texto_d(l, &num28, 231, y + 37, d, t->texto); }
		texto_d(l, &letra12, 233, fino ? y + 24 : act ? y + 50 : y + 31, "MHz", t->tenue);
	}
	if (!act) {             /* la guardia, donde se ve sin buscarla: y si no está escuchando, se dice */
		txt_t g = { "", 0 }; color_t cg = t->tenue;
		guardia_linea(v, t, &g, &cg);
		if (g.n) texto_corta(l, &letra12, 14, y + 31, 92, g.t, cg);
		return;
	}
	/* lo que se transmitiría: tono, desplazamiento y si está permitido */
	txt_t s = { "", 0 };
	const modem_t md = c->modo == M_APRS ? modem_de(v->aj ? v->aj->modem : MODEM_1200, c->hz) : MD_NADA;
	if (c->modo == M_APRS && md != MD_AFSK1200) mas(&s, modem_nombre(md));          /* cómo se escucha aquí el APRS */
	else if (c->modo == M_FM || c->modo == M_APRS) {
		mas(&s, c->modo == M_APRS ? modem_nombre(md) : c->estrecho ? "NFM" : "FM");
		if (c->tono) { mas(&s, "  T "); deci(&s, c->tono, 1); }
		if (c->desplaza) { mas(&s, c->desplaza > 0 ? "  +" : "  -"); deci(&s, (c->desplaza < 0 ? -c->desplaza : c->desplaza) / 100000, 1); }
	} else if (c->modo == M_CW && v->aj) {           /* el manipulador, que es lo que cambia al emitir */
		static const char *const mn[] = { "STRAIGHT", "IAMBIC A", "IAMBIC B" };
		mas(&s, mn[v->aj->cw.manip % 3]);
		if (v->aj->cw.manip) { mas(&s, " "); num(&s, v->aj->cw.wpm, 1); }
	} else if (c->modo == M_AM && aire_833(c->hz)) {        /* canal de 8,33 kHz: arriba, su número; aquí, la frecuencia */
		mas(&s, "ON "); deci(&s, (int32_t)((aire_hz(c->hz) + 50u) / 100u), 4);
	} else mas(&s, receptor_de(c->hz, (modo_t)c->modo) == RX_SI4732 ? "RX SI4732" : "RX BK4819");
	if (c->modo == M_CW && v->cw && (v->cw->tx || v->cw->suena)) {      /* manipulando: se ve si sale o solo suena */
		const int sale = v->cw->tx;
		texto(l, &letra12, 14, y + 75, s.t, t->tenue);
		insignia(l, t, sale ? 177 : 163, y + 73, sale ? 54 : 68, sale ? "TX CW" : "PRACTICE", sale ? t->rojo : t->ambar, v->cw->abajo);
		return;
	}
	const uint32_t paso = vfo_paso(c);
	mas(&s, "  STEP "); if (paso == PASO_833) mas(&s, "8.33k"); else if (paso < 1000u) { num(&s, (int32_t)paso, 1); mas(&s, "Hz"); } else { if (paso % 1000u == 0) num(&s, (int32_t)(paso / 1000u), 1); else deci(&s, (int32_t)(paso / 100u), 1); mas(&s, "k"); }
	if (c->modo == M_APRS && !modem_emite(md)) { const char *so = md == MD_NADA ? "" : "RX ONLY"; pie_franja(l, t, y, s.t, so, t->tenue); return; }
	const tx_tipo_t q = c->modo == M_CW ? TX_CW : c->modo == M_APRS ? TX_DATOS : TX_FM;
	permiso_t p = TX_FUERA;
	if (c->modo == M_CW) p = tx_permiso(c->hz, CW_ANCHO, q); else if (c->modo == M_FM) p = tx_permiso_voz(vfo_tx_hz(c), modem_ancho_hz(md) ? modem_ancho_hz(md) : vfo_ancho(c), v->aj && v->aj->bcn.voice_alert); else if (c->modo == M_APRS) p = tx_permiso(vfo_tx_hz(c), modem_ancho_hz(md) ? modem_ancho_hz(md) : vfo_ancho(c), q);
	const char *mo = c->modo == M_CW && v->aj && v->aj->cw.practica ? "PRACTICE" : tx_motivo(p, q);
	pie_franja(l, t, y, s.t, mo, p == TX_SI ? t->verde : p == TX_FUERA ? t->tenue : t->ambar);
}
static int abierta(const vista_t *v, int f)     /* la función de la pantalla que se ve */
{
	switch (v->cual) {
	case P_BALIZA: return f == FN_BCN || f == FN_BEACON;
	case P_ESCRIBIR: if (v->titulo) return f == FN_SETTINGS; return f == FN_MSG;
	case P_MENSAJES: case P_CHARLA: case P_RAPIDOS: return f == FN_MSG;
	case P_ESTACIONES: case P_FICHA: return f == (v->solo_wx ? FN_WX : FN_SLIST);
	case P_BRUJULA: return f == FN_COMPASS;
	case P_MAPA: return f == FN_MAP;
	case P_FM: return f == FN_FM;
	case P_GUARDIA: return f == FN_WATCH;
	case P_DSC: case P_DSC1: return f == FN_DSC;
	case P_EPIRB: case P_EPIRB1: case P_BUSCAR: return f == FN_EPIRB;
	case P_SAME: return f == FN_SAME;
	case P_ASL: return f == FN_ASL;
	case P_SAT: case P_SAT1: return f == FN_SAT;
	case P_GPS: return f == FN_GPS;
	case P_ALTURA: return f == FN_ALT;
	case P_RELOJ: return f == FN_CLOCK;
	case P_AJUSTES: case P_GRUPO: case P_BUSCA: return f == FN_SETTINGS;
	default: return 0;
	}
}
static void teclas(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const int enf = v->cual == P_FMENU;
	caja(l, 3, 287, 34, 30, 6, enf ? t->ambar : t->cian, enf ? t->ambar : t->cian);
	texto_c(l, &letra18, 20, 291, "F", t->fondo);
	for (int i = 0; i < 4; i++) {
		const int x = 39 + i * 50, f = v->aj->programa[i], act = abierta(v, f), k = f == FN_MSG ? msj_sin_leer(&v->aprs->msj, 0) : 0;
		const char c[2] = { (char)('1' + i), 0 };
		caja(l, x, 287, 48, 30, 6, t->tecla, act || v->asigna ? t->ambar : t->tborde);
		texto(l, &letra12, x + 4, 286, c, t->tenue);
		const fuente_t *fu = texto_ancho(&letra15, fn_nombre[f]) > 42 ? &letra12 : &letra15;
		texto_c(l, fu, x + 24, fu == &letra12 ? 298 : 296, fn_nombre[f], f == FN_NADA ? t->apagado : act ? t->ambar : t->texto);
		if (k) { txt_t q = { "", 0 }; num(&q, k > 9 ? 9 : k, 1); caja(l, x + 35, 284, 15, 15, 7, t->rojo, t->rojo); texto_c(l, &letra12, x + 43, 284, q.t, t->fondo); }
	}
}
static void avisar(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	if (!v->aviso[0]) return;
	const int h = v->pregunta ? 58 : 34, y = 150 - h / 2, w = 206;
	caja(l, 120 - w / 2, y, w, h, 8, t->tecla, t->ambar);
	texto_c(l, &letra18, 120, y + 6, v->aviso, t->ambar);
	if (v->pregunta) { texto_c(l, &letra15, 70, y + 33, "OK  YES", t->texto); texto_c(l, &letra15, 170, y + 33, "BACK  NO", t->texto); }
}
/* EA7JRS: tarjeta emergente de RX, coloreada por clase (estación nueva / mensaje); sobre cualquier pantalla, estilo Yaesu */
static void pop_card(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	if (!v->pop.ms) return;
	const color_t azul = RGB(0x0A84FF), blanco = RGB(0xFFFFFF);
	const color_t c = v->pop.cls == POP_WX ? t->cian : v->pop.cls == POP_OBJ ? t->ambar : v->pop.cls == POP_MSG ? azul : t->verde;
	const int x = 6, y = 120, w = 228, h = 78;
	caja(l, x, y, w, h, 10, c, c);
	sec(l, x + 10, y + 7, w - 20, v->pop.head, blanco);
	texto(l, &letra18, x + 10, y + 24, v->pop.l1, blanco);
	texto_corta(l, &letra15, x + 10, y + 49, w - 20, v->pop.l2, blanco);
}
void baliza_linea(lienzo_t *l, const vista_t *v, const tema_t *t, int y)
{
	const bcn_espera_t e = baliza_espera((&v->aprs->bcn), v->tx_abierta);
	const bcn_cfg_t *c = &(&v->aprs->bcn)->cfg;
	static const char *const m[N_BCN] = { "OFF", "FIXED", "SMART", "SLOT" };
	caja(l, 3, y, 234, 36, 6, t->panel, t->borde);
	texto(l, &letra12, 10, y + 2, "BEACON", t->tenue);
	txt_t q = { "", 0 };
	mas(&q, c->indicativo[0] ? c->indicativo : "NOCALL"); if (c->ssid) { mas(&q, "-"); num(&q, c->ssid, 1); }
	mas(&q, "  "); mas(&q, m[c->modo < N_BCN ? c->modo : 0]);
	texto(l, &letra15, 10, y + 15, q.t, t->texto);
	char lo[10] = "------"; int32_t la, ln;
	if (c->a_mano) geo_locator(c->lat_e5, c->lon_e5, 6, lo); else if (gps.fix && gps_best(&la, &ln)) geo_locator(la, ln, 6, lo);
	texto_d(l, &mono13, 231, y + 3, lo, gps.fix || c->a_mano ? t->tenue : t->apagado);
	if (e == BCN_LISTA) {
		const uint32_t f = baliza_falta_s((&v->aprs->bcn));
		txt_t r = { "", 0 }; hms(&r, (int)(f / 60 % 100), (int)(f % 60), -1);
		texto_d(l, &mono13, 231, y + 17, r.t, t->verde);
	} else texto_d(l, &letra15, 231, y + 15, baliza_motivo(e), e == BCN_APAGADA ? t->apagado : t->ambar);
}
static void operacion(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	int y = 21;
	for (int i = 0; i < 2; i++) { franja(l, v, t, i, y); y += (v->vfo->activo == i ? 94 : 50) + 3; }
	caja(l, 3, y, 234, 34, 6, t->panel, t->borde);
	smetro(l, v, t, 9, y + 6);
	y += 37;
	if (nav_de(&v->vfo->l[v->vfo->activo].c)) { radiofaro(l, v, t, y); return; }
	if (ibp_band(v->vfo->l[v->vfo->activo].c.hz) >= 0) { baliza_ibp(l, v, t, y); return; }    /* una frecuencia de las balizas IBP */
	if (v->vfo->l[v->vfo->activo].c.modo == M_WFM) { emisora_fm(l, v, t, y); return; }        /* radio comercial: lo que dice su RDS */      /* ahí solo hay AM, y es solo escucha */
	static const uint8_t fila[6] = { M_FM, M_AM, M_LSB, M_USB, M_CW, M_APRS };
	const canal_t *c = &v->vfo->l[v->vfo->activo].c;
	const color_t k = v->vfo->activo ? t->cian : t->verde;
	for (int i = 0; i < 6; i++) {
		const int m = fila[i], act = c->modo == m || (m == M_FM && c->modo == M_WFM), vale = modo_vale(c->hz, (modo_t)m);
		caja(l, 3 + i * 39, y, 38, 30, 6, act ? k : t->tecla, act ? k : t->tborde);
		texto_c(l, &letra15, 22 + i * 39, y + 6, i == 0 && c->modo == M_WFM ? "WFM" : modos[m], act ? t->fondo : vale ? t->texto : t->apagado);
	}
	baliza_linea(l, v, t, 246);
}

/* ---- DISP: brújula, GPS y reloj ---- */
void pestanas(lienzo_t *l, const tema_t *t, int cual)
{
	static const char *const n[4] = { "COMPASS", "GPS", "ALTITUDE", "CLOCK" };
	static const uint8_t w[4] = { 62, 46, 66, 52 };
	int x = 3;
	for (int i = 0; i < 4; i++) {
		const int act = i == cual;
		caja(l, x, 22, w[i], 20, 9, act ? t->cian : t->fondo, act ? t->cian : t->tborde);
		texto_c(l, &letra15, x + w[i] / 2, 23, n[i], act ? t->fondo : t->tenue);
		x += w[i] + 2;
	}
}
void dato(lienzo_t *l, const tema_t *t, int x, int y, int w, const char *nombre, const char *valor, color_t c)
{
	caja(l, x, y, w, 36, 6, t->panel, t->borde);
	texto(l, &letra12, x + 7, y + 2, nombre, t->tenue);
	texto(l, &mono18, x + 7, y + 14, valor, c);
}
void polar(int cx, int cy, int r, int g, int *x, int *y)         /* octavos; g: grados desde arriba */
{
	const double a = g * M_PI_D / 180.0;
	const double s = m_sin(a) * r, c = m_cos(a) * r;
	*x = cx + (int)(s < 0 ? s - 0.5 : s + 0.5); *y = cy - (int)(c < 0 ? c - 0.5 : c + 0.5);
}
static void brujula(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const int cx = 120 * 8, cy = 142 * 8, hay_rumbo = gps.hdg_conf != 0, rumbo = (gps.hdg10 + 5) / 10 % 360;
	const int giro = v->rumbo_arriba && hay_rumbo ? rumbo : 0;
	pestanas(l, t, 0);
	caja(l, 3, 45, 234, 198, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 47, v->rumbo_arriba ? "HEADING UP" : "NORTH UP", t->tenue);
	if (v->destino.hay) texto(l, &letra15, 10, 60, v->destino.nombre, v->aj->mob ? t->rojo : t->ambar);
	if (v->aj->mob) {
		txt_t q = { "", 0 };
		if (v->mob_s) { const int mi = (int)((v->aprs->s + 1 - v->mob_s) / 60); if (mi >= 60) { num(&q, mi / 60, 1); mas(&q, " h "); } num(&q, mi % 60, 1); mas(&q, " min"); } else { hms(&q, v->aj->mob_h % 24, v->aj->mob_m % 60, -1); mas(&q, "z"); }
		texto(l, &letra18, 10, 76, q.t, t->rojo);
	}
	insignia(l, t, 188, 50, 42, v->rumbo_arriba ? "HDG-UP" : "N-UP", t->tenue, 0);
	aro(l, cx, cy, 72 * 8, 12, t->tborde);
	aro(l, cx, cy, 46 * 8, 6, t->borde);
	for (int g = 0; g < 360; g += 10) {
		int x0, y0, x1, y1;
		polar(cx, cy, 71 * 8, g - giro, &x0, &y0); polar(cx, cy, (g % 90 == 0 ? 60 : g % 30 == 0 ? 63 : 67) * 8, g - giro, &x1, &y1);
		linea(l, x0, y0, x1, y1, g % 30 ? 8 : 14, g % 30 ? t->apagado : t->tenue);
	}
	for (int i = 0; i < 4; i++) {
		static const char *const n[4] = { "N", "E", "S", "W" };
		int x, y;
		polar(cx, cy, 53 * 8, i * 90 - giro, &x, &y);
		texto_c(l, &letra18, x / 8, y / 8 - 11, n[i], i ? t->texto : t->rojo);
	}
	if (hay_rumbo) {        /* por dónde vamos: el GPS no es una brújula magnética; parado, es el último y va apagado */
		int x, y, x2, y2, x3, y3;
		const color_t c = gps.hdg_live ? t->verde : t->apagado;
		polar(cx, cy, 34 * 8, rumbo - giro, &x, &y); polar(cx, cy, 12 * 8, rumbo - giro + 145, &x2, &y2); polar(cx, cy, 12 * 8, rumbo - giro - 145, &x3, &y3);
		triangulo(l, x, y, x2, y2, x3, y3, c);
	}
	int32_t la, lo;
	txt_t d = { "", 0 }, r = { "", 0 };
	if (v->destino.hay && gps_best(&la, &lo)) {
		const int g = geo_bearing_e5(la, lo, v->destino.lat_e5, v->destino.lon_e5);
		const uint32_t m = geo_metres_e5(la, lo, v->destino.lat_e5, v->destino.lon_e5);
		int x, y;
		polar(cx, cy, 44 * 8, g - giro, &x, &y); linea(l, cx, cy, x, y, 24, v->aj->mob ? t->rojo : t->ambar);
		polar(cx, cy, 71 * 8, g - giro, &x, &y); aro(l, x, y, 44, 44, v->aj->mob ? t->rojo : t->ambar);
		num(&r, g, 3); mas(&r, "\xB0 "); mas(&r, rosa(g));
		if (m < 1000) { num(&d, (int32_t)m, 1); mas(&d, " m"); } else if (m < 100000) { deci(&d, (int32_t)((m + 50) / 100), 1); mas(&d, " km"); } else { num(&d, (int32_t)((m + 500) / 1000), 1); mas(&d, " km"); }
	} else { mas(&r, "---"); mas(&d, "---"); }
	aro(l, cx, cy, 24, 24, t->verde);
	texto(l, &letra12, 10, 208, "BEARING", t->tenue); texto(l, &mono18, 10, 219, r.t, t->ambar);
	texto_d(l, &letra12, 230, 208, "DISTANCE", t->tenue); texto_d(l, &mono18, 230, 219, d.t, t->texto);
	txt_t s = { "", 0 }, c = { "", 0 };
	if (gps.fix) { num(&s, gps.speed_kmh10 / 10, 1); mas(&s, " km/h"); } else mas(&s, "---");
	if (hay_rumbo) { num(&c, rumbo, 3); mas(&c, "\xB0 "); mas(&c, rosa(rumbo)); } else mas(&c, "MOVE");
	dato(l, t, 3, 246, 116, "SPEED", s.t, t->texto);
	dato(l, t, 121, 246, 116, gps.hdg_live || !hay_rumbo ? "COURSE (GPS)" : "LAST COURSE", c.t, gps.hdg_live ? t->texto : t->apagado);
}
static color_t color_sistema(const tema_t *t, int s) { return s == 0 ? t->verde : s == 2 ? t->rojo : s == 3 ? t->cian : t->tenue; }
static void pantalla_gps(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	(void)v;
	pestanas(l, t, 1);
	txt_t a = { "", 0 }, b = { "", 0 }, q = { "", 0 };
	caja(l, 3, 45, 234, 58, 6, t->panel, t->borde);
	if (gps.fix || gps.had_fix) { int32_t la, lo; gps_best(&la, &lo); coordenada(&a, la, 'N', 'S', 2); coordenada(&b, lo, 'E', 'W', 3); }
	else { mas(&a, "--\xB0--.---'"); mas(&b, "---\xB0--.---'"); }
	const color_t cp = gps.fix ? t->texto : t->apagado;
	texto(l, &letra12, 10, 48, "LAT", t->tenue); texto(l, &mono18, 40, 47, a.t, cp);
	texto(l, &letra12, 10, 66, "LON", t->tenue); texto(l, &mono18, 32, 65, b.t, cp);
	char lo[10] = "--------"; int32_t la, ln;
	if (gps.had_fix && gps_best(&la, &ln)) geo_locator(la, ln, 8, lo);
	texto(l, &letra12, 10, 84, "LOCATOR", t->tenue); texto(l, &mono18, 58, 83, lo, gps.fix ? t->cian : t->apagado);
	mas(&q, !gps.fix ? "NO FIX" : gps.mode == 2 ? "2D" : "3D");
	texto_d(l, &letra18, 230, 48, q.t, gps.fix ? gps_good() ? t->verde : t->ambar : t->rojo);
	txt_t h = { "", 0 };
	if (gps.fix) { mas(&h, "HDOP "); deci(&h, gps.hdop10, 1); } else if (gps.had_fix) { num(&h, (int32_t)(gps.age_s / 60), 1); mas(&h, " min ago"); }
	texto_d(l, &letra12, 230, 68, h.t, t->tenue);
	txt_t e = { "", 0 }; const int m = gps_error_m(); if (m) { mas(&e, "+/-"); num(&e, m, 1); mas(&e, " m"); }
	texto_d(l, &letra12, 230, 84, e.t, t->tenue);

	caja(l, 3, 106, 234, 98, 6, t->panel, t->borde);
	txt_t n = { "", 0 }; mas(&n, "SATELLITES  "); num(&n, gps.used, 1); mas(&n, " used / "); num(&n, gps.in_view, 1); mas(&n, " in view");
	texto(l, &letra12, 10, 108, n.t, t->tenue);
	const int cab = 16;
	int k = 0;
	for (int i = 0; i < gps.nsat && k < cab; i++) {
		const gps_sat_t *s = &gps.sat[i];
		const int x = 10 + k * 14, alto = s->snr > 50 ? 50 : s->snr;
		const color_t c = color_sistema(t, GPS_SYS(s));
		rect(l, x, 186 - 56, 11, 56, t->tecla);
		if (s->sys & GPS_SAT_USED) rect(l, x, 186 - alto - 6 * (alto > 0), 11, alto + 6 * (alto > 0), c);
		else if (alto) caja(l, x, 186 - alto - 6, 11, alto + 6, 1, t->panel, c);
		txt_t p = { "", 0 }; num(&p, s->prn, 1);
		texto_c(l, &letra12, x + 6, 187, p.t, s->sys & GPS_SAT_USED ? t->texto : t->apagado);
		k++;
	}
	if (!k) texto_c(l, &letra15, 120, 146, "NO SATELLITES", t->apagado);
	texto(l, &letra12, 178, 108, "GPS", t->verde); texto(l, &letra12, 202, 108, "BEIDOU", t->rojo);

	txt_t al = { "", 0 }, ve = { "", 0 };
	if (gps.alt_ok) { num(&al, gps.alt_dm / 10, 1); mas(&al, " m"); } else mas(&al, "---");
	if (gps.fix) { deci(&ve, gps.speed_kmh10, 1); mas(&ve, " km/h"); } else mas(&ve, "---");
	dato(l, t, 3, 207, 116, "ALTITUDE", al.t, t->texto);
	dato(l, t, 121, 207, 116, "SPEED", ve.t, t->texto);
	baliza_linea(l, v, t, 246);
}
static int dia_semana(int y, int m, int d) { static const uint8_t t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; if (m < 3) y--; return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; }
static void reloj(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const ds[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
	static const char *const ms[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
	static const uint8_t dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	pestanas(l, t, 3);
	caja(l, 3, 45, 234, 86, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 48, "UTC", t->tenue);
	txt_t h = { "", 0 }, f = { "", 0 }, z = { "", 0 }, zz = { "", 0 };
	if (gps.tod_ok) hms(&h, gps.hour, gps.minute, gps.second); else mas(&h, "--:--:--");
	texto_c(l, &num42, 120, 55, h.t, color_hora(t));
	if (gps.have_time) { mas(&f, ds[dia_semana(2000 + gps.year, gps.month, gps.day)]); mas(&f, "  "); num(&f, gps.day, 2); mas(&f, " "); mas(&f, ms[(gps.month + 11) % 12]); mas(&f, " "); num(&f, 2000 + gps.year, 4); }
	else mas(&f, "NO DATE");
	texto_c(l, &letra18, 120, 105, f.t, gps.have_time ? t->texto : t->apagado);

	caja(l, 3, 134, 234, 44, 6, t->panel, t->borde);
	mas(&zz, "LOCAL  UTC"); if (v->huso >= 0) mas(&zz, "+"); num(&zz, v->huso, 1);
	texto(l, &letra12, 10, 136, zz.t, t->tenue);
	if (gps.tod_ok) {
		const int hh = gps.hour + v->huso, otro = hh < 0 ? -1 : hh > 23 ? 1 : 0;
		hms(&z, (hh + 24) % 24, gps.minute, -1);
		if (otro && gps.have_time) {
			const int bis = gps.month == 2 && gps.year % 4 == 0;
			int d = gps.day + otro, m = gps.month;
			if (d > dm[m - 1] + bis) { d = 1; m = m % 12 + 1; } else if (d < 1) { m = (m + 10) % 12 + 1; d = dm[m - 1] + (m == 2 && gps.year % 4 == 0); }
			txt_t o = { "", 0 }; num(&o, d, 2); mas(&o, " "); mas(&o, ms[m - 1]);
			texto_d(l, &letra15, 230, 152, o.t, t->tenue);
		}
	} else mas(&z, "--:--");
	texto(l, &num28, 10, 146, z.t, t->texto);

	/* de dónde sale la hora y cuánto puede fallar: de eso depende que valga para las balizas */
	caja(l, 3, 181, 234, 62, 6, t->panel, t->borde);
	static const char *const src[] = { "NONE", "GPS", "APRS", "BY HAND", "RDS", "RTC" };
	texto(l, &letra12, 10, 183, "TIME SOURCE", t->tenue);
	texto(l, &letra15, 10, 195, gps.time_src < 6 ? src[gps.time_src] : "?", color_hora(t));
	txt_t er = { "", 0 }, tu = { "", 0 };
	const uint32_t e = baliza_error_ms();
	if (e < 1000) mas(&er, "< 1 s"); else if (e < 3600000u) { deci(&er, (int32_t)(e / 100), 1); mas(&er, " s"); } else mas(&er, "UNKNOWN");
	texto_d(l, &letra12, 230, 183, "MAX ERROR", t->tenue); texto_d(l, &mono13, 230, 196, er.t, color_hora(t));
	mas(&tu, baliza_hora_vale() ? "GOOD FOR TIMESTAMP AND SLOTS" : "NOT USED FOR BEACONS");
	sec(l, 10, 222, 220, tu.t, baliza_hora_vale() ? t->verde : t->ambar);
	baliza_linea(l, v, t, 246);
}
static void pantalla_baliza(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const baliza_t *b = (&v->aprs->bcn);
	const bcn_cfg_t *c = &b->cfg;
	const bcn_espera_t e = baliza_espera(b, v->tx_abierta);
	static const char *const modo[N_BCN] = { "OFF", "FIXED", "SMART", "SLOT" };
	static const char *const perfil[N_SB] = { "STANDARD", "WALKING", "CYCLING", "DRIVING", "SAILING" };
	texto(l, &letra18, 6, 21, "MY BEACON", t->texto);
	texto_d(l, &mono13, 234, 25, "144.8000", t->tenue);

	caja(l, 3, 45, 234, 62, 6, t->panel, e == BCN_LISTA ? t->verde : t->ambar);
	texto(l, &letra12, 10, 47, "NEXT", t->tenue);
	if (e == BCN_LISTA || e == BCN_TX_CERRADA) {
		const uint32_t s = baliza_falta_s(b);
		txt_t r = { "", 0 }; hms(&r, (int)(s / 60 % 100), (int)(s % 60), -1);
		texto(l, &num42, 10, 57, r.t, e == BCN_LISTA ? t->verde : t->apagado);
	} else texto(l, &num42, 10, 57, "--:--", t->apagado);
	if (e != BCN_LISTA) insignia(l, t, 150, 51, 82, baliza_motivo(e), t->ambar, 1);
	txt_t u = { "", 0 };
	texto_d(l, &letra12, 230, 74, "LAST", t->tenue);
	if (b->ult_hay) { hms(&u, b->ult_h, b->ult_m, b->ult_s); mas(&u, "z"); } else mas(&u, "--:--:--");
	texto_d(l, &mono13, 230, 87, u.t, t->texto);

	txt_t m = { "", 0 }, d = { "", 0 };
	mas(&m, modo[c->modo < N_BCN ? c->modo : 0]);
	if (c->modo == BCN_SMART) mas(&d, perfil[c->perfil < N_SB ? c->perfil : 0]);
	else if (c->modo == BCN_TURNO) { const int s = baliza_turno(c); mas(&d, "+"); hms(&d, s / 60, s % 60, -1); mas(&d, "/"); num(&d, baliza_intervalo(c->cada_s) / 60, 1); mas(&d, "m"); }
	else if (c->modo == BCN_FIJA) { num(&d, c->cada_s / 60, 1); mas(&d, " min"); }
	dato(l, t, 3, 110, 116, "MODE", m.t, t->texto);
	dato(l, t, 121, 110, 116, c->modo == BCN_TURNO ? "MY SLOT" : c->modo == BCN_SMART ? "PROFILE" : "EVERY", d.t, t->texto);

	/* la trama, tal como saldría ahora */
	caja(l, 3, 149, 234, 94, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 151, "PACKET ON THE AIR", t->tenue);
	static uint8_t f[256]; static char tx[320];
	const int n = baliza_trama(b, f, (int)sizeof f);
	if (n && ax25_to_tnc2(f, n, tx, (int)sizeof tx)) {
		int y = 165;
		const char *p = tx;
		while (*p && y < 230) {
			char lin[33]; int k = 0;
			while (*p && k < 32) { const uint8_t ch = (uint8_t)*p++; lin[k++] = (char)(ch >= 32 && ch < 127 ? ch : '\xB7'); }
			lin[k] = 0;
			texto(l, &mono13, 9, y, lin, y == 165 ? t->cian : t->texto);
			y += 15;
		}
	} else texto(l, &letra15, 10, 185, "NOTHING TO SEND YET", t->apagado);
	txt_t o = { "", 0 };
	texto(l, &letra12, 10, 226, c->hora ? baliza_hora_vale() ? "TIMESTAMP: ON" : "TIMESTAMP: WAITING GPS TIME" : "TIMESTAMP: OFF", c->hora && !baliza_hora_vale() ? t->ambar : t->tenue);
	mas(&o, "SENT "); num(&o, (int32_t)b->enviadas, 1);
	texto_d(l, &letra12, 230, 226, o.t, t->tenue);
	baliza_linea(l, v, t, 246);
}

void pantalla(lienzo_t *l, const void *vista)
{
	const vista_t *v = vista;
	const tema_t *t = &temas[v->tema < N_TEMAS ? v->tema : TEMA_OSCURO];
	rect(l, 0, l->y0, ANCHO, FRANJA, t->fondo);
	estado(l, v, t);
	switch (v->cual) {
	case P_BRUJULA: brujula(l, v, t); break;
	case P_GPS: pantalla_gps(l, v, t); break;
	case P_RELOJ: reloj(l, v, t); break;
	case P_BALIZA: pantalla_baliza(l, v, t); break;
	case P_ESTACIONES: estaciones(l, v, t); break;
	case P_FICHA: ficha(l, v, t); break;
	case P_MENSAJES: mensajes(l, v, t); break;
	case P_CHARLA: charla(l, v, t); break;
	case P_ESCRIBIR: escribir(l, v, t); break;
	case P_RAPIDOS: rapidos(l, v, t); break;
	case P_MAPA: mapa(l, v, t); break;
	case P_GUARDIA: guardia(l, v, t); break;
	case P_DSC: dsc_pant(l, v, t); break;
	case P_DSC1: dsc_ficha(l, v, t); break;
	case P_EPIRB: epirb(l, v, t); break;
	case P_EPIRB1: epirb_ficha(l, v, t); break;
	case P_BUSCAR: buscar(l, v, t); break;
	case P_SAME: same_pant(l, v, t); break;
	case P_SAT: satelites(l, v, t); break;
	case P_SAT1: satelite(l, v, t); break;
	case P_FM: radio_fm(l, v, t); break;
	case P_ALTURA: altitud(l, v, t); break;
	case P_FMENU: menu_f(l, v, t); break;
	case P_AJUSTES: ajustes_grupos(l, v, t); break;
	case P_GRUPO: case P_BUSCA: ajustes_lista(l, v, t); break;
	case P_ACERCA: acerca(l, v, t); break;
	case P_DIAG: diagnostico(l, v, t); break;
	case P_ASL: allstar(l, v, t); break;
	default: operacion(l, v, t); break;
	}
	teclas(l, v, t);
	avisar(l, v, t);
	pop_card(l, v, t);
	alerta_ventana(l, v, t);
}
