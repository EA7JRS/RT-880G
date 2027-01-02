/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Ventana de alerta, guardia, DSC, balizas de 406 MHz, búsqueda por señal y SAME. Solo recepción: aquí nadie contesta. */
#include <string.h>
#include "analog.h"
#include "geo.h"
#include "gps.h"
#include "piezas.h"
#include "dschf.h"

/* ---- lo común ---- */
static color_t color_nivel(const tema_t *t, int n) { return n >= NV_SOCORRO ? t->rojo : n == NV_URGENCIA ? t->ambar : t->cian; }
static int fuera(const lienzo_t *l, int y, int h) { return y >= l->y0 + FRANJA || y + h <= l->y0; }
static void cabecera(lienzo_t *l, const tema_t *t, const char *n, int k, const char *der, color_t c)
{
	const int x = texto(l, &letra18, 6, 20, n, t->texto);
	txt_t q = { "", 0 };
	if (k >= 0) { num(&q, k, 1); texto(l, &letra15, x + 6, 22, q.t, t->tenue); }
	texto_d(l, &mono13, 234, 25, der, c);
}
static void hace(txt_t *o, const vista_t *v, uint32_t s) { edad(o, v->aprs->s > s ? v->aprs->s - s : 0); mas(o, " AGO"); }
static void posicion(txt_t *o, int32_t la, int32_t lo) { coordenada(o, la, 'N', 'S', 2); mas(o, "  "); coordenada(o, lo, 'E', 'W', 3); }
static void renglon(lienzo_t *l, const tema_t *t, int y, const char *n, const char *s, color_t c)
{
	if (!s[0]) return;
	texto(l, &letra12, 10, y + 2, n, t->tenue);
	texto_corta(l, &letra15, 66, y, 166, s, c);
}

/* ---- la ventana: encima de cualquier pantalla ---- */
void alerta_ventana(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const alertas_t *q = v->al;
	if (!q->n) return;
	const alerta_t *a = &q->a[0];
	const color_t c = color_nivel(t, a->nivel);
	rect(l, 0, 19, 240, 267, t->fondo);
	caja(l, 1, 21, 238, 263, 8, t->fondo, c);
	caja(l, 1, 21, 238, 33, 8, c, c); rect(l, 1, 44, 238, 10, c);
	texto_c(l, &letra18, 120, 27, a->titulo, t->fondo);
	texto_c(l, &letra18, 120, 57, a->que, c);
	texto_c(l, &letra15, 120, 80, a->quien, t->texto);
	txt_t p = { "", 0 }, h = { "", 0 }, k = { "", 0 };
	if (a->hay_pos) posicion(&p, a->lat, a->lon); else mas(&p, "NO POSITION");
	texto_c(l, a->hay_pos ? &mono13 : &letra15, 120, 102, p.t, a->hay_pos ? t->texto : t->ambar);
	rumbo_a(l, v, t, 122, a->lat, a->lon, a->hay_pos);
	hace(&h, v, a->s); if (a->veces > 1) { mas(&h, "  \xB7  "); num(&h, a->veces, 1); mas(&h, " TIMES"); }
	texto(l, &letra15, 12, 192, h.t, t->tenue);
	if (q->n > 1) { mas(&k, "1 OF "); num(&k, q->n, 1); insignia(l, t, 180, 193, 48, k.t, t->ambar, 1); }
	texto_c(l, &letra12, 120, 213, "THIS RADIO ANSWERS NOBODY", t->tenue);
	txt_t ch = { "", 0 }; if (a->canal) { mas(&ch, "CH "); num(&ch, a->canal % 1000, 2); }
	const char *const b[3] = { "OK", "#", "BACK" }, *const n[3] = { "SHOW", ch.t, "CLOSE" };
	for (int i = 0; i < 3; i++) {
		if (!n[i][0]) continue;
		caja(l, 10 + i * 74, 231, 72, 46, 6, t->tecla, t->tborde);
		texto_c(l, &letra12, 46 + i * 74, 233, b[i], t->cian);
		texto_c(l, &letra18, 46 + i * 74, 247, n[i], t->texto);
	}
}

/* ---- guardia ---- */
static const char *const gu_nombre[N_GUARDIAS] = { "CH 16", "DSC", "406", "SAME" };
void guardia_linea(const vista_t *v, const tema_t *t, txt_t *o, color_t *c)
{
	int oye = -1, k = 0, vigila = 0;
	for (int g = 0; g < N_GUARDIAS; g++) { const guardia_estado_t e = escucha_estado(v->esc, g); k += e != GE_OFF; vigila += e == GE_GUARDIA; if (e == GE_OYENDO) oye = g; }
	if (!k) return;
	if (oye >= 0) { mas(o, "HEARING "); mas(o, gu_nombre[oye]); *c = t->rojo; return; }
	if (!vigila) { mas(o, "WATCH PAUSED"); *c = t->ambar; return; }
	mas(o, "WATCH");
	for (int g = 0; g < N_GUARDIAS; g++) if (escucha_estado(v->esc, g) != GE_OFF) { mas(o, " "); mas(o, g ? gu_nombre[g] : "16"); }
	*c = t->verde;
}
void guardia(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	static const char *const que[N_GUARDIAS] = { "Marine distress and calling, voice", "Marine digital calls, channel 70", "EPIRB, PLB and ELT beacons", "Weather alerts, USA and Canada" };
	static const char *const es[] = { "OFF", "WATCHING", "HEARING IT", "PAUSED: RADIO BUSY", "PAUSED: OTHER SCREEN" };
	cabecera(l, t, "WATCH", -1, "ONE RECEIVER", t->tenue);
	for (int g = 0; g < N_GUARDIAS; g++) {
		const int y = 45 + g * 51, act = g == v->sel % N_GUARDIAS;
		const guardia_estado_t e = v->aj->guardia >> g & 1 ? escucha_estado(v->esc, g) == GE_OFF ? GE_GUARDIA : escucha_estado(v->esc, g) : GE_OFF;
		const color_t c = e == GE_OFF ? t->apagado : e == GE_GUARDIA ? t->verde : e == GE_OYENDO ? t->rojo : t->ambar;
		if (fuera(l, y, 49)) continue;
		caja(l, 3, y, 234, 49, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		rect(l, 4, y + 7, 3, 35, c);
		texto(l, &letra18, 14, y + 1, gu_nombre[g], e == GE_OFF ? t->tenue : t->texto);
		txt_t f = { "", 0 }; const uint32_t hz = g == GU_SAME ? noaa_hz[v->esc->same_canal] : gu_sint[g].hz;
		deci(&f, (int32_t)(hz / 1000), 3); texto_d(l, &mono13, 230, y + 5, f.t, t->tenue);
		sec(l, 14, y + 19, 214, que[g], t->tenue);
		sec(l, 14, y + 34, 90, es[e], c);
		txt_t p = { "", 0 };
		if (e != GE_OFF && v->esc->ult_s[g]) { mas(&p, "HEARD "); edad(&p, v->esc->s + 1 - v->esc->ult_s[g]); mas(&p, " AGO"); }
		else if (e == GE_GUARDIA && v->esc->hay_pct) { mas(&p, "ON IT "); num(&p, v->esc->pct[g], 1); mas(&p, "% OF THE TIME"); }
		sec_d(l, 230, y + 34, 125, p.t, t->tenue);
	}
	caja(l, 3, 250, 234, 33, 6, t->fondo, t->ambar);
	texto_c(l, &letra12, 120, 252, "Short looks while the main channel is quiet.", t->ambar);
	texto_c(l, &letra12, 120, 266, "Not a substitute for a marine DSC radio.", t->ambar);
}

/* ---- DSC ---- */
void dsc_nombre(int i, char o[16]) { uint32_t k = dsc_list[i].key; for (int j = 0; j < 8; j++) { o[j] = (char)('A' + (k & 15u)); k >>= 4; } o[8] = 0; }
int dsc_canal(const dsc_call_t *c)
{
	if (c->rx_ch && dsc_ch_hz(c->rx_ch)) return c->rx_ch;
	return c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS || c->cat == DSC_CAT_URGENCY ? 16 : 0;
}
int lista_dsc(uint8_t *ix)
{
	for (int i = 0; i < ndsc; i++) { int k = i; for (; k && dsc_list[ix[k - 1]].last_s < dsc_list[i].last_s; k--) ix[k] = ix[k - 1]; ix[k] = (uint8_t)i; }
	return ndsc;
}
int donde_dsc(const vista_t *v, const uint8_t *ix, int n) { char o[16]; for (int i = 0; i < n; i++) { dsc_nombre(ix[i], o); if (!strcmp(o, v->elegida)) return i; } return 0; }
static int nivel_dsc(const dsc_call_t *c) { return c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS ? NV_SOCORRO : c->cat == DSC_CAT_URGENCY ? NV_URGENCIA : NV_AVISO; }
static const char *titulo_dsc(const dsc_call_t *c)
{
	if (c->fmt == DSC_FMT_DISTRESS) return "DISTRESS";
	if (c->cat == DSC_CAT_DISTRESS) return c->tc1 == 110 ? "DISTRESS ACK" : "DISTRESS RELAY";
	if (c->cat == DSC_CAT_URGENCY) return "URGENCY";
	return c->cat == DSC_CAT_SAFETY ? "SAFETY" : c->fmt == DSC_FMT_INDIV ? "INDIVIDUAL" : c->fmt == DSC_FMT_GROUP ? "GROUP" : c->fmt == DSC_FMT_ALL ? "ALL SHIPS" : c->fmt == DSC_FMT_AREA ? "AREA" : "ROUTINE";
}
static void mmsi(txt_t *o, uint32_t m) { char b[16]; *dsc_mmsi(b, m) = 0; mas(o, b); }
static void que_dsc(txt_t *o, const dsc_call_t *c)
{
	if (c->nature) mas(o, dsc_nature_name(c->nature));
	else if (c->rx_ch) { mas(o, "Channel "); num(o, c->rx_ch % 1000, 2); }
	else if (c->rx_hz) { deci(o, (int32_t)(c->rx_hz / 100), 1); mas(o, " kHz"); }
	else if (c->tc1) mas(o, dsc_tc1_name(c->tc1));
}
/* Quién ha acusado el socorro de este buque: si alguien con medios ya lo sabe, importa verlo */
static uint32_t acusado(uint32_t buque)
{
	for (int i = 0; i < ndsc; i++) { const dsc_call_t *c = &dsc_list[i].c; if (c->fmt != DSC_FMT_DISTRESS && c->cat == DSC_CAT_DISTRESS && c->tc1 == 110 && c->distress == buque) return c->self; }
	return 0;
}
static int para_mi(const vista_t *v, const dsc_call_t *c)
{
	int32_t la = 0, lo = 0;
	const int hay = aqui(v, &la, &lo);
	for (int i = 0; i < 2; i++) {
		uint32_t m = 0;
		for (const char *p = v->aj->mmsi[i]; *p >= '0' && *p <= '9'; p++) m = m * 10u + (uint32_t)(*p - '0');
		if (m && dsc_for_me(c, m, hay, la, lo)) return 1;
	}
	return 0;
}
static void donde_esta(txt_t *o, const vista_t *v, int hay, int32_t lat, int32_t lon)
{
	int32_t la, lo;
	if (!hay) { mas(o, "no position"); return; }
	if (!aqui(v, &la, &lo)) { posicion(o, lat, lon); return; }
	lejos(o, geo_metres_e5(la, lo, lat, lon)); mas(o, " "); mas(o, rosa(geo_bearing_e5(la, lo, lat, lon)));
}
static void pie_escucha(lienzo_t *l, const tema_t *t, const char *a, color_t c, const char *b)
{
	caja(l, 3, 250, 234, 33, 6, t->panel, t->borde);
	texto_c(l, &letra15, 120, 250, a, c);
	texto_c(l, &letra12, 120, 268, b, t->tenue);
}
void dsc_pant(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	uint8_t ix[NDSC];
	const int n = lista_dsc(ix), sel = donde_dsc(v, ix, n), a = primera(sel, n, 5);
	char hf[20] = "";
	if (v->dsc_banda) { txt_t b = { "", 0 }; const uint32_t f = dschf_hz[(v->dsc_banda - 1) % DSCHF_N]; num(&b, (int32_t)(f / 1000), 1); if (f % 1000) { mas(&b, "."); num(&b, (int32_t)(f % 1000 / 100), 1); } mas(&b, " kHz"); memcpy(hf, b.t, sizeof hf - 1); }
	cabecera(l, t, "DSC", n, v->dsc_banda ? hf : "156.525  CH 70", v->oir_canal ? t->apagado : t->cian);
	if (!n) { texto_c(l, &letra18, 120, 120, "NO CALLS YET", t->apagado); texto_c(l, &letra15, 120, 148, "Distress and calling, digital", t->tenue); }
	for (int i = a; i < n && i < a + 5; i++) {
		const dsc_heard_t *h = &dsc_list[ix[i]];
		const dsc_call_t *c = &h->c;
		const int y = 45 + (i - a) * 41, act = i == sel, mio = para_mi(v, c);
		const color_t k = color_nivel(t, nivel_dsc(c));
		if (fuera(l, y, 39)) continue;
		caja(l, 3, y, 233, 39, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		rect(l, 4, y + 6, 3, 27, k);
		txt_t q = { "", 0 }, m = { "", 0 }, e = { "", 0 }, d = { "", 0 };
		que_dsc(&q, c); mmsi(&m, dsc_ship(c)); edad(&e, v->aprs->s - h->last_s); donde_esta(&d, v, c->has_pos, c->lat_e5, c->lon_e5);
		const int x = texto(l, &letra15, 13, y, titulo_dsc(c), k);
		sec(l, x + 6, y + 2, 224 - x - 30, q.t, t->texto);
		sec_d(l, 230, y + 2, 30, e.t, t->tenue);
		texto(l, &mono13, 13, y + 20, m.t, t->texto);
		if (mio) insignia(l, t, 82, y + 19, 50, "FOR YOU", t->verde, 1);
		sec_d(l, 230, y + 21, 94, c->has_pos || nivel_dsc(c) == NV_SOCORRO ? d.t : dsc_mmsi_kind(dsc_ship(c)), c->has_pos ? t->ambar : t->tenue);
	}
	barra(l, t, n, 5, a);
	txt_t p = { "", 0 }, o = { "", 0 };
	if (v->oir_canal) { mas(&p, "LISTENING ON CH "); num(&p, v->oir_canal % 1000, 2); mas(&o, "BACK: CHANNEL 70"); }
	else if (v->dsc_banda) { mas(&p, "LISTENING ON "); mas(&p, hf); mas(&p, " USB"); mas(&o, "0 BAND  \xB7  "); num(&o, (int32_t)dschf_stats.llamadas, 1); mas(&o, " READ"); if (dschf_stats.al_reves) { mas(&o, ", "); num(&o, (int32_t)dschf_stats.al_reves, 1); mas(&o, " SWAPPED"); } }
	else { mas(&p, "LISTENING ON CHANNEL 70"); mas(&o, "0 BAND  "); mas(&o, v->aj->canal_auto ? "* AUTO CHANNEL ON" : "* AUTO CHANNEL OFF"); mas(&o, "  \xB7  "); num(&o, (int32_t)dsc_calls, 1); mas(&o, " READ, "); num(&o, (int32_t)dsc_bad, 1); mas(&o, " BAD"); }
	pie_escucha(l, t, p.t, v->oir_canal ? t->verde : t->cian, o.t);
}
void dsc_ficha(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	uint8_t ix[NDSC];
	const int n = lista_dsc(ix);
	if (!n) { texto_c(l, &letra18, 120, 140, "NO LONGER IN THE LIST", t->apagado); return; }
	const dsc_heard_t *h = &dsc_list[ix[donde_dsc(v, ix, n)]];
	const dsc_call_t *c = &h->c;
	const color_t k = color_nivel(t, nivel_dsc(c));
	txt_t q = { "", 0 }, m = { "", 0 }, e = { "", 0 }, w = { "", 0 };
	caja(l, 3, 21, 234, 48, 6, t->panel, k);
	texto(l, &letra18, 10, 22, titulo_dsc(c), k);
	que_dsc(&q, c); texto_corta(l, &letra15, 10, 46, 140, q.t, t->texto);
	hace(&e, v, h->last_s); texto_d(l, &letra15, 231, 23, e.t, t->texto);
	num(&w, h->count, 1); mas(&w, h->count == 1 ? " TIME" : " TIMES"); texto_d(l, &letra12, 231, 41, w.t, t->tenue);
	if (para_mi(v, c)) insignia(l, t, 181, 51, 50, "FOR YOU", t->verde, 1);
	rumbo_a(l, v, t, 72, c->lat_e5, c->lon_e5, c->has_pos);
	if (c->has_pos && c->utc >= 0) { txt_t u = { "", 0 }; hms(&u, c->utc / 100, c->utc % 100, -1); mas(&u, "z"); texto_d(l, &letra12, 231, 107, "POSITION AT", t->tenue); texto_d(l, &mono13, 231, 121, u.t, t->texto); }
	caja(l, 3, 141, 234, 109, 6, t->panel, t->borde);
	int y = 144;
	mmsi(&m, dsc_ship(c)); mas(&m, "  "); mas(&m, dsc_mmsi_kind(dsc_ship(c)));
	renglon(l, t, y, c->distress ? "ABOUT" : "FROM", m.t, t->texto); y += 17;
	if (c->distress && c->self != c->distress) { txt_t s = { "", 0 }; mmsi(&s, c->self); mas(&s, "  "); mas(&s, dsc_mmsi_kind(c->self)); renglon(l, t, y, "SENT BY", s.t, t->texto); y += 17; }
	if (c->addr) { txt_t s = { "", 0 }; mmsi(&s, c->addr); renglon(l, t, y, "TO", s.t, t->texto); y += 17; }
	if (c->has_pos) { txt_t s = { "", 0 }; posicion(&s, c->lat_e5, c->lon_e5); renglon(l, t, y, "POSITION", s.t, t->texto); y += 17; }
	if (c->sub && c->sub != 126) { renglon(l, t, y, "THEN", dsc_tc1_name(c->sub), t->texto); y += 17; }
	if (nivel_dsc(c) == NV_SOCORRO && y < 235) {
		const uint32_t ac = acusado(dsc_ship(c));
		txt_t s = { "", 0 };
		if (ac) { mmsi(&s, ac); mas(&s, "  "); mas(&s, dsc_mmsi_kind(ac)); } else mas(&s, "Nobody heard doing it");
		renglon(l, t, y, "ACK BY", s.t, ac ? t->verde : t->ambar); y += 17;
	} else if (c->eos == DSC_EOS_REQ && y < 235) { renglon(l, t, y, "WANTS", "An answer. This radio sends none", t->ambar); y += 17; }
	if (c->errors && y < 235) { txt_t s = { "", 0 }; num(&s, c->errors, 1); mas(&s, " symbols repaired"); renglon(l, t, y, "QUALITY", s.t, t->tenue); }
	txt_t ch = { "", 0 }; const int can = dsc_canal(c);
	if (can) { mas(&ch, "CH "); num(&ch, can % 1000, 2); }
	botones(l, v, t, c->has_pos ? "GO TO" : "", ch.t, "LIST");
}

/* ---- balizas de 406 MHz ---- */
int lista_406(uint8_t *ix)
{
	for (int i = 0; i < nb406; i++) { int k = i; for (; k && b406_list[ix[k - 1]].last_s < b406_list[i].last_s; k--) ix[k] = ix[k - 1]; ix[k] = (uint8_t)i; }
	return nb406;
}
int donde_406(const vista_t *v, const uint8_t *ix, int n) { for (int i = 0; i < n; i++) if (!strcmp(b406_list[ix[i]].m.hexid, v->elegida)) return i; return 0; }
static const char *pais(uint16_t m)     /* los más vistos por aquí; el resto, con su número */
{
	static const struct { uint16_t de, a; const char *n; } p[] = { { 205, 205, "Belgium" }, { 211, 211, "Germany" }, { 215, 215, "Malta" }, { 219, 220, "Denmark" }, { 224, 225, "Spain" }, { 226, 228, "France" },
		{ 232, 235, "UK" }, { 236, 236, "Gibraltar" }, { 237, 241, "Greece" }, { 242, 242, "Morocco" }, { 244, 246, "Netherlands" }, { 247, 247, "Italy" }, { 250, 250, "Ireland" }, { 255, 255, "Madeira" },
		{ 257, 259, "Norway" }, { 263, 263, "Portugal" }, { 265, 266, "Sweden" }, { 316, 316, "Canada" }, { 338, 338, "USA" }, { 366, 369, "USA" }, { 603, 603, "Angola" }, { 605, 605, "Algeria" } };
	for (unsigned i = 0; i < sizeof p / sizeof p[0]; i++) if (m >= p[i].de && m <= p[i].a) return p[i].n;
	return 0;
}
static color_t color_406(const tema_t *t, const b406_msg_t *m) { return b406_distress(m) ? t->rojo : t->tenue; }
void epirb(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	uint8_t ix[NB406];
	const int n = lista_406(ix), sel = donde_406(v, ix, n), a = primera(sel, n, 5);
	cabecera(l, t, "BEACONS", n, "406.031", t->cian);
	if (!n) { texto_c(l, &letra18, 120, 120, "NO BEACONS HEARD", t->apagado); texto_c(l, &letra15, 120, 148, "EPIRB, PLB and ELT, 406 MHz", t->tenue); }
	for (int i = a; i < n && i < a + 5; i++) {
		const b406_beacon_t *b = &b406_list[ix[i]];
		const b406_msg_t *m = &b->m;
		const int y = 45 + (i - a) * 41, act = i == sel;
		const color_t k = color_406(t, m);
		if (fuera(l, y, 39)) continue;
		caja(l, 3, y, 233, 39, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		rect(l, 4, y + 6, 3, 27, k);
		txt_t e = { "", 0 }, d = { "", 0 }, q = { "", 0 };
		edad(&e, v->aprs->s - b->last_s); donde_esta(&d, v, m->has_pos, m->lat_e5, m->lon_e5);
		int x = texto(l, &letra15, 13, y, b406_distress(m) ? "ALERT" : m->selftest ? "SELF-TEST" : "TEST", k);
		texto(l, &letra15, x + 6, y, m->type[0] ? m->type : "Beacon", t->texto);
		sec_d(l, 230, y + 2, 30, e.t, t->tenue);
		mas(&q, m->id[0] ? m->id : m->hexid);
		sec(l, 13, y + 21, 118, q.t, t->tenue);
		sec_d(l, 230, y + 21, 92, d.t, m->has_pos ? t->ambar : t->tenue);
	}
	barra(l, t, n, 5, a);
	txt_t o = { "", 0 }; mas(&o, "# SEARCH ON 121.5  \xB7  "); num(&o, (int32_t)b406_syncs, 1); mas(&o, " BURSTS, "); num(&o, (int32_t)b406_bad, 1); mas(&o, " BAD");
	pie_escucha(l, t, "LISTENING ON 406 MHz", t->cian, o.t);
}
void epirb_ficha(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	uint8_t ix[NB406];
	const int n = lista_406(ix);
	if (!n) { texto_c(l, &letra18, 120, 140, "NO LONGER IN THE LIST", t->apagado); return; }
	const b406_beacon_t *b = &b406_list[ix[donde_406(v, ix, n)]];
	const b406_msg_t *m = &b->m;
	const color_t k = color_406(t, m);
	txt_t e = { "", 0 }, w = { "", 0 }, c = { "", 0 }, s = { "", 0 }, h = { "", 0 };
	caja(l, 3, 21, 234, 48, 6, t->panel, k);
	texto(l, &letra18, 10, 22, m->type[0] ? m->type : "BEACON", k);
	texto(l, &letra15, 10, 46, b406_distress(m) ? "REAL ALERT" : m->selftest ? "SELF-TEST: NO ALERT" : "TEST: NO ALERT", k);
	hace(&e, v, b->last_s); texto_d(l, &letra15, 231, 23, e.t, t->texto);
	num(&w, b->bursts, 1); mas(&w, b->bursts == 1 ? " BURST" : " BURSTS"); texto_d(l, &letra12, 231, 41, w.t, t->tenue);
	hace(&h, v, b->first_s); if (b->bursts > 1) { txt_t f = { "", 0 }; mas(&f, "FIRST "); mas(&f, h.t); texto_d(l, &letra12, 231, 54, f.t, t->tenue); }
	rumbo_a(l, v, t, 72, m->lat_e5, m->lon_e5, m->has_pos);
	caja(l, 3, 141, 234, 109, 6, t->panel, t->borde);
	int y = 144;
	renglon(l, t, y, "ID", m->id[0] ? m->id : "-", t->texto); y += 17;
	const char *p = pais(m->country); if (p) { mas(&c, p); mas(&c, "  "); } num(&c, m->country, 3);
	renglon(l, t, y, "COUNTRY", c.t, t->texto); y += 17;
	if (m->has_pos) { posicion(&s, m->lat_e5, m->lon_e5); renglon(l, t, y, "POSITION", s.t, t->texto); y += 17; }
	else { renglon(l, t, y, "POSITION", "Not sent. Search on 121.5", t->ambar); y += 17; }
	renglon(l, t, y, "PROTOCOL", m->proto ? m->proto : "", t->texto); y += 17;
	texto(l, &letra12, 10, y + 2, "HEX ID", t->tenue); texto(l, &mono13, 66, y + 2, m->hexid, t->cian); y += 17;
	renglon(l, t, y, "HOMING", m->homing == 2 ? "121.5 MHz" : m->homing ? "Other or none" : "Not said", t->tenue);
	botones(l, v, t, m->has_pos ? "GO TO" : "", "SEARCH", "DELETE");
}

/* ---- buscarla por la señal ---- */
void buscar(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const busca_t *b = v->bus;
	cabecera(l, t, "SEARCH", -1, b->en406 ? "406.031 FM" : "121.500 AM", t->cian);
	caja(l, 3, 45, 234, 62, 6, t->panel, t->borde);
	txt_t d = { "", 0 }, p = { "", 0 };
	num(&d, v->dbm, 1); texto_d(l, &num42, 150, 47, d.t, t->texto); texto(l, &letra15, 156, 76, "dBm", t->tenue);
	texto_d(l, &letra12, 230, 48, "STRONGEST", t->tenue);
	if (b->hay_pico) num(&p, b->pico, 1); else mas(&p, "---");
	texto_d(l, &mono18, 230, 60, p.t, t->ambar);
	if (b->atenua) insignia(l, t, 186, 84, 44, "ATT ON", t->rojo, 1);
	/* el último minuto: girar despacio y mirar el hueco o el máximo */
	caja(l, 3, 110, 234, 66, 6, t->panel, t->borde);
	texto(l, &letra12, 10, 111, "LAST MINUTE", t->tenue);
	int lo = 0, hi = -200;
	for (int i = 0; i < b->n; i++) { if (b->h[i] < lo) lo = b->h[i]; if (b->h[i] > hi) hi = b->h[i]; }
	if (hi - lo < 12) { const int m = (hi + lo) / 2; hi = m + 6; lo = m - 6; }
	for (int i = 0; i < b->n; i++) {
		const int h = 2 + (b->h[i] - lo) * 44 / (hi - lo), x = 10 + (N_SENAL - b->n + i) * 220 / N_SENAL;
		rect(l, x, 172 - h, 3, h, b->hay_pico && b->h[i] >= b->pico ? t->ambar : t->verde);
	}
	/* hacia donde se oyó más fuerte */
	rumbo_a(l, v, t, 179, b->pla, b->plo, b->hay_pico && (b->pla | b->plo) != 0);
	texto_d(l, &letra12, 231, 214, "TO WHERE IT WAS", t->tenue); texto_d(l, &letra12, 231, 228, "STRONGEST", t->tenue);
	const int elt = an_heard.elt;
	caja(l, 3, 248, 234, 35, 6, elt ? t->rojo : t->panel, elt ? t->rojo : t->borde);
	texto_c(l, &letra15, 120, 249, elt ? "DISTRESS TONE HEARD" : b->en406 ? "WAITING FOR A BURST" : "NO DISTRESS TONE", elt ? t->fondo : t->tenue);
	texto_c(l, &letra12, 120, 267, "* 121.5/406   # ATT   OK BEEP   0 RESET", elt ? t->fondo : t->tenue);
}

/* ---- SAME ---- */
void same_pant(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	txt_t f = { "", 0 }; deci(&f, (int32_t)(noaa_hz[v->esc->same_canal] / 1000), 3); mas(&f, " NOAA");
	cabecera(l, t, "SAME", v->n_same, f.t, t->cian);
	if (!v->n_same) { texto_c(l, &letra18, 120, 110, "NO ALERTS HEARD", t->apagado); texto_c(l, &letra15, 120, 138, "Only sent in the USA and Canada", t->ambar); }
	for (int i = 0; i < v->n_same; i++) {
		const same_msg_t *m = &v->same[i].m;
		const int y = 45 + i * 51, act = i == v->sel, lv = same_event_level(m->ev);
		const color_t k = !v->same[i].mia ? t->apagado : lv >= 3 ? t->rojo : lv == 2 ? t->ambar : lv ? t->cian : t->tenue;
		if (fuera(l, y, 49)) continue;
		caja(l, 3, y, 234, 49, 6, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		rect(l, 4, y + 7, 3, 35, k);
		const char *n = same_event_name(m->ev), *o = same_org_name(m->org);
		txt_t e = { "", 0 }, u = { "", 0 }, z = { "", 0 };
		edad(&e, v->aprs->s - v->same[i].s);
		texto_corta(l, &letra15, 13, y, 180, n ? n : m->ev, k); sec_d(l, 230, y + 2, 30, e.t, t->tenue);
		sec(l, 13, y + 18, 214, o ? o : m->org, t->texto);
		hms(&u, m->hh, m->mm, -1); mas(&u, "z for "); num(&u, m->dur_min / 60, 1); mas(&u, ":"); num(&u, m->dur_min % 60, 2);
		sec(l, 13, y + 33, 110, u.t, t->tenue);
		if (v->same[i].mia) mas(&z, "YOUR AREA"); else if (m->nloc) { num(&z, (int32_t)m->loc[0], 6); if (m->nloc_sent > 1) { mas(&z, " +"); num(&z, m->nloc_sent - 1, 1); } }
		sec_d(l, 230, y + 33, 100, z.t, v->same[i].mia ? t->verde : t->tenue);
	}
	pie_escucha(l, t, "LISTENING TO THE STRONGEST", t->cian, v->aj->condado[0] ? "OTHER COUNTIES: LISTED, NO ALARM" : "# SETS YOUR COUNTY");
}

/* ---- ACARS: los mensajes entre aviones y tierra ---- */
const uint32_t acars_hz[ACARS_N] = { 131725000u, 131525000u, 131825000u, 131550000u };        /* los tres de Europa (AIC 10/23) y el principal del resto del mundo */
void acars_pant(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	txt_t f = { "", 0 }; deci(&f, (int32_t)(acars_hz[v->acars_canal % ACARS_N] / 1000), 3); mas(&f, " AM");
	cabecera(l, t, "ACARS", v->n_acars, f.t, t->cian);
	if (!v->n_acars) { texto_c(l, &letra18, 120, 110, "NO MESSAGES YET", t->apagado); texto_c(l, &letra15, 120, 138, "Aircraft data: listen near an airport", t->tenue); }
	for (int i = 0; i < v->n_acars; i++) {
		const acars_t *m = &v->acars[i].m;
		const int y = 42 + i * 22, act = i == v->sel;
		if (fuera(l, y, 21)) continue;
		caja(l, 3, y, 234, 21, 5, act ? t->tecla : t->panel, act ? t->cian : t->borde);
		txt_t q = { "", 0 }, e = { "", 0 };
		mas(&q, m->matricula); if (m->vuelo[0]) { mas(&q, " "); mas(&q, m->vuelo); }
		edad(&e, v->aprs->s - v->acars[i].s);
		texto(l, &letra12, 9, y + 4, m->de_tierra ? "UP" : "DN", m->de_tierra ? t->ambar : t->verde);
		texto_corta(l, &letra15, 30, y + 1, 130, q.t, t->texto);
		texto_d(l, &letra12, 196, y + 4, m->etiqueta, t->tenue); texto_d(l, &letra12, 231, y + 4, e.t, t->tenue);
	}
	if (v->n_acars) {
		const acars_t *m = &v->acars[v->sel < v->n_acars ? v->sel : 0].m;
		const char *q = acars_que(m->etiqueta);
		const int y = 46 + v->n_acars * 22;
		texto(l, &letra12, 8, y, q[0] ? q : m->de_tierra ? "GROUND TO AIRCRAFT" : "AIRCRAFT TO GROUND", t->cian);
		if (m->sigue) texto_d(l, &letra12, 231, y, "MORE FOLLOWS", t->ambar);
		parrafo(l, &letra12, 8, y + 15, 224, 13, (247 - y - 15) / 13, m->n ? m->texto : "(no text)", m->n ? t->texto : t->tenue);
	}
	pie_escucha(l, t, "RECEIVE ONLY: DO NOT SHARE", t->ambar, "* # CHANNEL   UP DOWN MESSAGE");
}
