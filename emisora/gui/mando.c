/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "mando.h"
#include <string.h>
#include "geo.h"
#include "gps.h"
#include "vor.h"
#include "vorid.h"
#include "rds.h"
#include "ax25.h"
#include "modem.h"
#include "tonefind.h"
#include "dschf.h"
#include "sonido.h"
#include "region.h"

enum { ES_MENSAJE, ES_DESTINO, ES_AJUSTE };
enum { PR_NADA, PR_FABRICA, PR_BORRAR, PR_MOB, PR_BALIZA };

static void copia(char *d, const char *s, unsigned max) { unsigned i = 0; for (; s[i] && i < max - 1; i++) d[i] = s[i]; d[i] = 0; }
static void aviso(mando_t *m, const char *s) { copia(m->v.aviso, s, sizeof m->v.aviso); m->aviso_ms = 2000; m->v.pregunta = PR_NADA; }
void mando_aviso(mando_t *m, const char *s) { if (!m->v.pregunta) aviso(m, s); }
static void pregunta(mando_t *m, const char *s, int que) { aviso(m, s); m->v.pregunta = (uint8_t)que; m->aviso_ms = 0; }
/* ¿Puede salir una trama APRS en lo que hay en el VFO? Con el módem que toque (fuera del modo APRS, el de 1200) y por el
 * plan de la región para datos que salen solos. TX_FUERA también si ese módem no emite. */
static permiso_t datos_permiso(const mando_t *m)
{
	const canal_t *c = vfo_ahora((vfo_t *)(uintptr_t)&m->vfo);
	const modem_t md = c->modo == M_APRS ? modem_de(m->aj.modem, c->hz) : MD_AFSK1200;
	const uint32_t an = modem_ancho_hz(md);
	return modem_emite(md) ? tx_permiso(vfo_tx_hz(c), an ? an : vfo_ancho(c), TX_DATOS) : TX_FUERA;
}
/* Telegrafía: en Operación y en CW, las dos teclas laterales son el manipulador */
static int en_cw(const mando_t *m) { return vfo_ahora((vfo_t *)(uintptr_t)&m->vfo)->modo == M_CW && m->v.cual == P_OPERACION && !m->v.bloqueo && !m->al.n && !m->v.pregunta; }
/* La región de la IARU: la elegida; si no, la de la posición (la puesta a mano, la del GPS o la última que dio); y
 * mientras no ha habido ninguna, la del huso horario, como en el DM-32 */
/* En telegrafía las laterales son el manipulador, salvo donde no lo hay */
static int manipula(const mando_t *m) { return en_cw(m) && !m->sin_manipulador; }
int mando_region(const mando_t *m)
{
	const bcn_cfg_t *b = &m->aj.bcn;
	int32_t la, lo;
	if (m->aj.region >= 1 && m->aj.region <= 3) return m->aj.region;
	if (b->a_mano) return region_of(b->lat_e5, b->lon_e5);
	if (gps_best(&la, &lo)) return region_of(la, lo);
	return m->aj.huso <= -3 && m->aj.huso >= -10 ? 2 : m->aj.huso >= 5 ? 3 : 1;
}
static void refleja(mando_t *m)
{
	vor_ajuste(m->aj.vor_aj); m->v.tema = m->aj.tema; m->v.huso = m->aj.huso; m->v.rumbo_arriba = m->aj.rumbo_arriba;
	cw_config(&m->aj.cw);
	bandas_region(m->v.region = (uint8_t)mando_region(m));
}

static void apila(mando_t *m)
{
	const vista_t *v = &m->v;
	if (m->n_hist == 8) { memmove(&m->hist[0], &m->hist[1], sizeof m->hist[0] * 7); m->n_hist = 7; }
	paso_t *p = &m->hist[m->n_hist++];
	p->cual = v->cual; p->sel = v->sel; p->boton = v->boton; p->con_obj = v->con_obj; p->grupo = v->grupo; p->solo_wx = v->solo_wx;
	memcpy(p->con, v->con, sizeof p->con); memcpy(p->elegida, v->elegida, sizeof p->elegida); p->pag = v->pag;
}
static void pon(mando_t *m, int p) { m->v.cual = (uint8_t)p; m->v.sel = m->v.boton = m->v.edita = m->v.asigna = m->v.desliza = 0; m->vfo.n_tecleo = 0; m->vfo.tecleo[0] = 0; }
static void ir(mando_t *m, int p)
{
	if (m->v.cual != P_FMENU && m->v.cual != p) apila(m);          /* del menú F se vuelve a donde se estaba */
	pon(m, p);
}
static void atras(mando_t *m)
{
	vista_t *v = &m->v;
	if (!m->n_hist) { pon(m, P_OPERACION); return; }
	const paso_t *p = &m->hist[--m->n_hist];
	pon(m, p->cual);
	v->sel = p->sel; v->boton = p->boton; v->con_obj = p->con_obj; v->grupo = p->grupo; v->solo_wx = p->solo_wx;
	memcpy(v->con, p->con, sizeof v->con); v->pag = p->pag;
}
static void casa(mando_t *m) { m->n_hist = 0; pon(m, P_OPERACION); }
/* SCAN, como en los Yaesu: ▲ o ▼ mantenida empieza; para en una señal (silenciador abierto) y sigue 2 s después de que
 * se vaya; cualquier tecla lo para. En VFO va por pasos en la banda; en MR, por las memorias. Con el silenciador
 * abierto (Squelch 0) pararía en cada paso: lo dice y no empieza */
void mando_scan(mando_t *m, int dir)
{
	if (!dir) { if (m->scan.dir) { m->scan.dir = 0; aviso(m, "SCAN STOP"); } return; }
	if (!m->aj.son.sql) { aviso(m, "SCAN: SET SQUELCH"); return; }
	if (m->vfo.l[m->vfo.activo].mr && m->vfo.n_mem < 2) { aviso(m, "NO MEMORIES"); return; }
	m->scan.dir = (int8_t)(dir > 0 ? 1 : -1); m->scan.parada = 0; m->scan.t = 0;
	aviso(m, dir > 0 ? "SCAN UP" : "SCAN DOWN");
}
#define SCAN_PASO_MS 150        /* lo que espera en cada canal antes de mirar el silenciador */
#define SCAN_SIGUE_MS 2000      /* tras irse la señal */
/* En banda lateral y telegrafía, de 1 kHz en 1 kHz por lo menos: con el paso fino no acabaría nunca */
static void scan_anda(mando_t *m)
{
	const lado_t *l = &m->vfo.l[m->vfo.activo];
	const int p = (int)vfo_paso(&l->c);
	vfo_girar(&m->vfo, m->scan.dir * (!l->mr && vfo_fino(&l->c) && p < 1000 ? 1000 / p : 1));
}
static void scan_tic(mando_t *m, uint32_t ms)
{
	if (m->scan.tecla_ms < 60000) m->scan.tecla_ms = (uint16_t)(m->scan.tecla_ms + (ms > 1000 ? 1000 : ms));
	if (!m->scan.dir) return;
	if (m->v.cual != P_OPERACION || m->al.n || m->v.bloqueo) { m->scan.dir = 0; return; }
	m->scan.t = (uint16_t)(m->scan.t + (ms > 1000 ? 1000 : ms));
	if (m->scan.parada) {
		if (m->v.abierto) m->scan.t = 0;
		else if (m->scan.t >= SCAN_SIGUE_MS) { m->scan.parada = 0; m->scan.t = 0; scan_anda(m); }
		if (!m->aviso_ms || m->aviso_ms < 300) aviso(m, "SCAN: BUSY");
		return;
	}
	if (m->scan.t < SCAN_PASO_MS) return;
	m->scan.t = 0;
	if (m->v.abierto) { m->scan.parada = 1; aviso(m, "SCAN: BUSY"); return; }
	scan_anda(m);
	if (!m->aviso_ms || m->aviso_ms < 300) aviso(m, m->scan.dir > 0 ? "SCAN UP" : "SCAN DOWN");
}
static void cambiado(mando_t *m) { ajustes_sella(&m->aj); m->guardar = 1; refleja(m); aprs_config(&m->aprs, &m->aj.bcn); }

static void pon_mob(mando_t *m)
{
	copia(m->v.destino.nombre, "MOB", sizeof m->v.destino.nombre);
	m->v.destino.lat_e5 = m->aj.mob_lat; m->v.destino.lon_e5 = m->aj.mob_lon; m->v.destino.hay = 1;
	m->sigue = 0;
}
void mando_inicio(mando_t *m, const ajustes_t *g, const memoria_t *mem, int n, uint32_t semilla)
{
	memset(m, 0, sizeof *m);
	if (g && ajustes_buenos(g)) m->aj = *g; else ajustes_fabrica(&m->aj);
	vfo_inicio(&m->vfo, mem, (uint16_t)n);
	aprs_inicio(&m->aprs, &m->aj.bcn, semilla);
	altura_inicio(&m->alt);
	m->v.vfo = &m->vfo; m->v.aprs = &m->aprs; m->v.ed = &m->ed; m->v.aj = &m->aj; m->v.alt = &m->alt; m->v.rastro = &m->rastro; m->v.alcance = 4;
	m->v.al = &m->al; m->v.esc = &m->esc; m->v.bus = &m->bus; m->v.pas = &m->pas; m->v.same = m->same; m->bar = &barrido_mem; m->v.bar = m->bar; m->bar_vano = 2; m->bar_vivo = 0; m->v.fm = &m->fm; m->v.cw = &m->cw;
	refleja(m);
	if (m->aj.mob) { pon_mob(m); m->v.cual = P_BRUJULA; mando_aviso(m, "MOB IS ACTIVE"); }          /* se apagó con un hombre al agua: sigue, y a la vista */
}

/* ---- textos ---- */
static void escribir_mensaje(mando_t *m, const char *a, const char *x)
{
	if (m->v.cual != P_ESCRIBIR) ir(m, P_ESCRIBIR); else pon(m, P_ESCRIBIR);
	copia(m->v.con, a, sizeof m->v.con);
	m->escribe = ES_MENSAJE; m->v.titulo = 0;
	editor_inicio(&m->ed, MSJ_LARGO, x);
}
static void pedir_destino(mando_t *m)
{
	ir(m, P_ESCRIBIR);
	m->escribe = ES_DESTINO; m->v.titulo = "SEND TO";
	editor_inicio(&m->ed, 9, "");
}
static void enviar(mando_t *m)
{
	vista_t *v = &m->v;
	if (m->escribe == ES_AJUSTE) {
		int max;
		char *d = aj_texto(&m->aj, m->id_texto, &max);
		if (d) {
			int n = m->ed.n;
			while (n && m->ed.t[n - 1] == ' ') m->ed.t[--n] = 0;
			if (m->id_texto == AJ_INDICATIVO) {
				int cifra = 0, letra = 0, malo = 0;
				for (int i = 0; i < n; i++) {
					char *c = &m->ed.t[i];
					if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32);
					if (*c >= '0' && *c <= '9') cifra = 1; else if (*c >= 'A' && *c <= 'Z') letra = 1; else malo = 1;
				}
				if (n && (malo || !cifra || !letra || n < 3)) { aviso(m, "NOT A CALLSIGN"); return; }
			}
			if (n && (m->id_texto == AJ_MMSI1 || m->id_texto == AJ_MMSI2 || m->id_texto == AJ_CONDADO)) {
				int malo = n != max;
				for (int i = 0; i < n; i++) if (m->ed.t[i] < '0' || m->ed.t[i] > '9') malo = 1;
				if (malo) { aviso(m, max == 9 ? "AN MMSI HAS 9 DIGITS" : "A COUNTY HAS 6 DIGITS"); return; }
			}
			copia(d, m->ed.t, (unsigned)max + 1);
			cambiado(m);
		}
		atras(m);
		return;
	}
	if (m->escribe == ES_DESTINO) {
		char a[10];
		copia(a, m->ed.t, sizeof a);
		for (char *c = a; *c; c++) if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 32);
		if (!msj_destino_vale(a, m->aprs.yo)) { aviso(m, "NOT A CALLSIGN"); return; }
		escribir_mensaje(m, a, "");
		return;
	}
	if (!m->aprs.yo[0]) { aviso(m, "SET YOUR CALLSIGN FIRST"); return; }
	if (!m->ed.n) { aviso(m, "WRITE SOMETHING"); return; }
	if (!aprs_mensaje(&m->aprs, v->con, m->ed.t)) { aviso(m, msj_texto_vale(m->ed.t) ? "LIST FULL" : "NOT ALLOWED IN APRS"); return; }
	char con[10];
	memcpy(con, v->con, sizeof con);
	/* a la conversación, y de ella se vuelve a donde se estaba antes de escribir */
	while (m->n_hist && (m->hist[m->n_hist - 1].cual == P_CHARLA || m->hist[m->n_hist - 1].cual == P_ESCRIBIR || m->hist[m->n_hist - 1].cual == P_RAPIDOS)) m->n_hist--;
	pon(m, P_CHARLA);
	memcpy(v->con, con, sizeof con);
	if (!v->tx_abierta) aviso(m, "KEPT: TX LOCKED");
}

/* ---- estaciones ---- */
static const estacion_t *elegida(const mando_t *m)
{
	const est_t *e = &m->aprs.est;
	for (int i = 0; i < e->n; i++) if (!strcmp(e->e[i].call, m->v.con) && !(e->e[i].fl & EST_OBJ) == !m->v.con_obj) return &e->e[i];
	return 0;
}
static int fijar_destino(mando_t *m, const estacion_t *e)
{
	if (m->aj.mob) { aviso(m, "MOB IS ACTIVE"); return 0; }         /* lo primero es volver a por él */
	if (!e || e->lat == APRS_NOPOS) { aviso(m, "NO POSITION"); return 0; }
	copia(m->v.destino.nombre, e->call, sizeof m->v.destino.nombre);
	m->v.destino.lat_e5 = e->lat; m->v.destino.lon_e5 = e->lon; m->v.destino.hay = 1;
	m->sigue = (uint8_t)(e->fl & EST_OBJ ? 2 : 1);
	return 1;
}
static void seguir_destino(mando_t *m)
{
	const est_t *e = &m->aprs.est;
	if (!m->sigue || !m->v.destino.hay) return;
	for (int i = 0; i < e->n; i++) if (!strcmp(e->e[i].call, m->v.destino.nombre) && !(e->e[i].fl & EST_OBJ) == (m->sigue == 1) && e->e[i].lat != APRS_NOPOS) {
		m->v.destino.lat_e5 = e->e[i].lat; m->v.destino.lon_e5 = e->e[i].lon;
	}
}
static void otro_destino(mando_t *m, int dir)  /* brújula: pasa por las estaciones con posición, la más cercana primero, y ninguna */
{
	uint8_t ix[N_EST];
	vista_t w = m->v;
	if (m->aj.mob) return;
	w.orden = ORD_DIST; w.solo_wx = 0;
	const int n = lista_est(&w, ix);
	int k = -1;
	for (int i = 0; i < n; i++) if (m->v.destino.hay && !strcmp(m->aprs.est.e[ix[i]].call, m->v.destino.nombre)) k = i;
	for (int i = 0; i <= n; i++) {
		k += dir;
		if (k >= n) k = -1;
		if (k < -1) k = n - 1;
		if (k == -1) { m->v.destino.hay = 0; m->v.destino.nombre[0] = 0; return; }
		if (m->aprs.est.e[ix[k]].lat != APRS_NOPOS) { fijar_destino(m, &m->aprs.est.e[ix[k]]); return; }
	}
}
static void abrir_ficha(mando_t *m, const estacion_t *e)
{
	ir(m, P_FICHA);
	copia(m->v.con, e->call, sizeof m->v.con); m->v.con_obj = (e->fl & EST_OBJ) != 0;
}
static void abrir_charla(mando_t *m, const char *con)
{
	char c[10];
	copia(c, con, sizeof c);
	if (m->v.cual != P_CHARLA) ir(m, P_CHARLA);
	copia(m->v.con, c, sizeof m->v.con);
}

/* ---- socorro ---- */
static int ir_a(mando_t *m, const char *n, int32_t la, int32_t lo)      /* una posición suelta: no se mueve sola */
{
	if (m->aj.mob) { aviso(m, "MOB IS ACTIVE"); return 0; }
	copia(m->v.destino.nombre, n, sizeof m->v.destino.nombre);
	m->v.destino.lat_e5 = la; m->v.destino.lon_e5 = lo; m->v.destino.hay = 1; m->sigue = 0;
	ir(m, P_BRUJULA);
	return 1;
}
static void escuchar_canal(mando_t *m, int c) { if (dsc_ch_hz(c)) { m->v.oir_canal = (uint16_t)c; m->callado_ms = 0; } }
static uint32_t cifras(const char *p) { uint32_t n = 0; while (*p >= '0' && *p <= '9') n = n * 10u + (uint32_t)(*p++ - '0'); return n; }
static int para_mi(const mando_t *m, const dsc_call_t *c)
{
	int32_t la = 0, lo = 0;
	const int hay = gps_best(&la, &lo);
	for (int i = 0; i < 2; i++) { const uint32_t k = cifras(m->aj.mmsi[i]); if (k && dsc_for_me(c, k, hay, la, lo)) return 1; }
	return 0;
}
static void suma(char *d, unsigned max, const char *s) { const unsigned n = (unsigned)strlen(d); if (n < max) copia(d + n, s, max - n); }
static void alerta_dsc(mando_t *m, const dsc_heard_t *h)
{
	const dsc_call_t *c = &h->c;
	const int mio = para_mi(m, c), soc = c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS;
	if (!dsc_alarm(c) && !mio) return;
	alerta_t a;
	memset(&a, 0, sizeof a);
	a.tipo = AL_DSC; a.nivel = soc ? NV_SOCORRO : c->cat == DSC_CAT_URGENCY ? NV_URGENCIA : NV_AVISO;
	*dsc_mmsi(a.clave, dsc_ship(c)) = 0;
	copia(a.titulo, c->fmt == DSC_FMT_DISTRESS ? "DSC DISTRESS" : soc ? c->tc1 == 110 ? "DISTRESS ACKNOWLEDGED" : "DISTRESS RELAY" : c->cat == DSC_CAT_URGENCY ? "DSC URGENCY" : "DSC CALL FOR YOU", sizeof a.titulo);
	copia(a.que, c->nature ? dsc_nature_name(c->nature) : c->tc1 ? dsc_tc1_name(c->tc1) : dsc_cat_name(c->cat), sizeof a.que);
	if (!soc && c->rx_ch && dsc_ch_hz(c->rx_ch)) { char q[] = "Wants channel 00"; q[14] = (char)('0' + c->rx_ch / 10 % 10); q[15] = (char)('0' + c->rx_ch % 10); copia(a.que, q, sizeof a.que); }
	copia(a.quien, "MMSI ", sizeof a.quien); suma(a.quien, sizeof a.quien, a.clave); suma(a.quien, sizeof a.quien, "  "); suma(a.quien, sizeof a.quien, dsc_mmsi_kind(dsc_ship(c)));
	a.hay_pos = c->has_pos; a.lat = c->lat_e5; a.lon = c->lon_e5; a.canal = (uint16_t)dsc_canal(c); a.s = m->aprs.s; a.veces = h->count;
	alerta_pon(&m->al, &a);
	/* como una marina: va al canal que dice, si se ha pedido y se está con el DSC */
	if (m->aj.canal_auto && a.canal && (mio || c->fmt == DSC_FMT_DISTRESS) && (m->v.cual == P_DSC || m->v.cual == P_DSC1) && !m->v.oir_canal && !m->v.dsc_banda) escuchar_canal(m, a.canal);
}
static void alerta_406(mando_t *m, const b406_beacon_t *b)
{
	const b406_msg_t *q = &b->m;
	if (!b406_distress(q)) return;          /* las autopruebas se apuntan, pero no alarman */
	alerta_t a;
	memset(&a, 0, sizeof a);
	a.tipo = AL_406; a.nivel = NV_SOCORRO;
	copia(a.clave, q->hexid, sizeof a.clave); copia(a.titulo, "406 MHz BEACON", sizeof a.titulo);
	copia(a.que, q->type && q->type[0] ? q->type : "Distress beacon", sizeof a.que); copia(a.quien, q->id[0] ? q->id : q->hexid, sizeof a.quien);
	a.hay_pos = q->has_pos; a.lat = q->lat_e5; a.lon = q->lon_e5; a.s = m->aprs.s; a.veces = b->bursts;
	alerta_pon(&m->al, &a);
}
static void alerta_same(mando_t *m, const same_msg_t *q)
{
	const uint32_t mio = cifras(m->aj.condado);
	const int es = same_matches(q, &mio, m->aj.condado[0] != 0);
	const int lv = same_event_level(q->ev);
	memmove(&m->same[1], &m->same[0], sizeof m->same[0] * (N_SAME - 1));
	m->same[0].m = *q; m->same[0].s = m->aprs.s; m->same[0].mia = (uint8_t)es;
	if (m->v.n_same < N_SAME) m->v.n_same++;
	if (!es || !lv) return;
	alerta_t a;
	memset(&a, 0, sizeof a);
	a.tipo = AL_SAME; a.nivel = (uint8_t)lv;
	copia(a.clave, q->ev, sizeof a.clave); suma(a.clave, sizeof a.clave, q->sender); copia(a.titulo, "WEATHER ALERT", sizeof a.titulo);
	copia(a.que, same_event_name(q->ev) ? same_event_name(q->ev) : q->ev, sizeof a.que); copia(a.quien, same_org_name(q->org) ? same_org_name(q->org) : q->org, sizeof a.quien);
	a.s = m->aprs.s; a.veces = 1;
	alerta_pon(&m->al, &a);
}
static void alerta_aprs(mando_t *m)     /* la que acaba de entrar */
{
	const est_t *e = &m->aprs.est;
	for (int i = 0; i < e->n; i++) if (e->e[i].fl & EST_EMERG && e->e[i].oida_s == m->aprs.s) {
		alerta_t a;
		memset(&a, 0, sizeof a);
		a.tipo = AL_APRS; a.nivel = NV_SOCORRO;
		copia(a.clave, e->e[i].call, sizeof a.clave); copia(a.titulo, "APRS EMERGENCY", sizeof a.titulo);
		copia(a.que, e->e[i].call, sizeof a.que); copia(a.quien, e->e[i].texto, sizeof a.quien);
		a.hay_pos = e->e[i].lat != APRS_NOPOS; if (a.hay_pos) { a.lat = e->e[i].lat; a.lon = e->e[i].lon; }
		a.s = m->aprs.s; a.veces = e->e[i].veces;
		alerta_pon(&m->al, &a);
	}
}

/* EA7JRS: timbre por proximidad (RNG RINGER del FT5DE): aviso NV_AVISO al entrar en rango una estación con posición (no
 * emergencia), una sola vez (flag EST_RNG; se limpia al salir de rango, así que al reentrar vuelve a sonar). Necesita fix
 * del GPS propio. Settings > APRS > Range ringer (km; 0 apagado). */
static void alerta_cerca(mando_t *m)
{
	if (!gps.had_fix) return;
	est_t *e = &m->aprs.est;
	const uint32_t km = m->aprs.bcn.cfg.rng_km;
	for (int i = 0; i < e->n; i++) {
		if (e->e[i].oida_s != m->aprs.s || e->e[i].lat == APRS_NOPOS || (e->e[i].fl & EST_EMERG)) continue;
		const int cerca = geo_metres_e5(gps.lat_e5, gps.lon_e5, e->e[i].lat, e->e[i].lon) <= km * 1000u;
		if (cerca && !(e->e[i].fl & EST_RNG)) {
			alerta_t a;
			memset(&a, 0, sizeof a);
			a.tipo = AL_RNG; a.nivel = NV_AVISO;
			copia(a.clave, e->e[i].call, sizeof a.clave); copia(a.titulo, "STATION IN RANGE", sizeof a.titulo);
			copia(a.que, e->e[i].call, sizeof a.que); copia(a.quien, e->e[i].texto, sizeof a.quien);
			a.hay_pos = 1; a.lat = e->e[i].lat; a.lon = e->e[i].lon;
			a.s = m->aprs.s; a.veces = e->e[i].veces;
			alerta_pon(&m->al, &a);
		}
		if (cerca) e->e[i].fl |= EST_RNG; else e->e[i].fl &= (uint8_t)~EST_RNG;
	}
}

/* EA7JRS: timbre de favoritos (CALL RINGER del FT5DE): aviso NV_AVISO al oír una estación anclada (EST_FAV) que no sea
 * emergencia; alerta_pon ya no repite la misma en 10 min. Se activa en Settings > APRS > Favourite ringer. */
static void alerta_fav(mando_t *m)
{
	const est_t *e = &m->aprs.est;
	for (int i = 0; i < e->n; i++) if ((e->e[i].fl & EST_FAV) && !(e->e[i].fl & EST_EMERG) && e->e[i].oida_s == m->aprs.s) {
		alerta_t a;
		memset(&a, 0, sizeof a);
		a.tipo = AL_FAV; a.nivel = NV_AVISO;
		copia(a.clave, e->e[i].call, sizeof a.clave); copia(a.titulo, "FAVOURITE HEARD", sizeof a.titulo);
		copia(a.que, e->e[i].call, sizeof a.que); copia(a.quien, e->e[i].texto, sizeof a.quien);
		a.hay_pos = e->e[i].lat != APRS_NOPOS; if (a.hay_pos) { a.lat = e->e[i].lat; a.lon = e->e[i].lon; }
		a.s = m->aprs.s; a.veces = e->e[i].veces;
		alerta_pon(&m->al, &a);
	}
}
/* EA7JRS: Voice Alert (FT5DE). Con Voice Alert encendido, la baliza propia sale con CTCSS 100,0 Hz y la placa pasa a cada
 * recepción el CTCSS medido (tonefind). Una estación oída con el tono de la región (±2 Hz) está en alcance simplex de voz:
 * aviso NV_AVISO y marca EST_VA (badge); alerta_pon ya no repite la misma en 10 min. El tono se pierde al oírla sin él.
 * Se activa en Settings > APRS > Voice Alert. */
static void alerta_va(mando_t *m, uint16_t tono10)
{
	const uint16_t va = baliza_va_ctcss10(&m->aprs.bcn.cfg);
	const int con_va = tono10 >= va - 20u && tono10 <= va + 20u;
	est_t *e = &m->aprs.est;
	for (int i = 0; i < e->n; i++) {
		if (e->e[i].oida_s != m->aprs.s || (e->e[i].fl & EST_EMERG)) continue;
		if (con_va && !(e->e[i].fl & EST_VA)) {
			alerta_t a;
			memset(&a, 0, sizeof a);
			a.tipo = AL_VA; a.nivel = NV_AVISO;
			copia(a.clave, e->e[i].call, sizeof a.clave); copia(a.titulo, "VOICE ALERT", sizeof a.titulo);
			copia(a.que, e->e[i].call, sizeof a.que); copia(a.quien, e->e[i].texto, sizeof a.quien);
			a.hay_pos = e->e[i].lat != APRS_NOPOS; if (a.hay_pos) { a.lat = e->e[i].lat; a.lon = e->e[i].lon; }
			a.s = m->aprs.s; a.veces = e->e[i].veces;
			alerta_pon(&m->al, &a);
		}
		if (con_va) e->e[i].fl |= EST_VA; else e->e[i].fl &= (uint8_t)~EST_VA;
	}
}
/* EA7JRS: tarjeta emergente de RX al estilo del pop-up APRS de los Yaesu. Salta al oír una estación por primera vez
 * (coloreada por clase: posición, objeto / ítem, meteorología) y al llegar un mensaje (clase mensaje). La emergencia
 * ya tiene su ventana de alerta roja. Duración y apagado como en los Yaesu (Settings > APRS > Pop-up card). */
static void pop_rx(mando_t *m, int r)
{
	static const uint16_t dur_s[] = { 0, 3, 5, 10, 60 };
	const uint16_t ms = (uint16_t)(dur_s[m->aprs.bcn.cfg.popup % 5] * 1000u);
	if (!ms) return;
	if (r == APRS_MENSAJE && m->aprs.msj.n) {
		const mensaje_t *g = &m->aprs.msj.m[m->aprs.msj.n - 1];
		const int grupo = g->estado == MSJ_DE_GRUPO;
		copia(m->v.pop.head, grupo ? "APRS BULLETIN" : "APRS MESSAGE", sizeof m->v.pop.head);
		copia(m->v.pop.l1, grupo && g->autor[0] ? g->autor : g->con, sizeof m->v.pop.l1);
		copia(m->v.pop.l2, g->texto, sizeof m->v.pop.l2);
		m->v.pop.cls = POP_MSG; m->v.pop.ms = ms;
		m->luz_ms = 0;                  /* un mensaje enciende la pantalla; una estación nueva, no: en un sitio con tráfico no se apagaría nunca */
		return;
	}
	if (r == APRS_EMERGENCIA || !m->aprs.nueva[0]) return;          /* la emergencia, por su alerta; si no hay estación nueva, nada */
	const est_t *e = &m->aprs.est;
	int i = 0; while (i < e->n && strcmp(e->e[i].call, m->aprs.nueva)) i++;
	if (i >= e->n) return;
	const estacion_t *s = &e->e[i];
	m->v.pop.cls = est_wx(s) ? POP_WX : s->fl & EST_OBJ ? POP_OBJ : POP_POS;
	copia(m->v.pop.head, est_wx(s) ? "WEATHER STATION" : s->fl & EST_OBJ ? "APRS OBJECT" : "NEW STATION", sizeof m->v.pop.head);
	copia(m->v.pop.l1, s->call, sizeof m->v.pop.l1);
	if (s->lat != APRS_NOPOS && gps.had_fix) {
		static const char *const rosa8[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
		uint32_t km = (geo_metres_e5(gps.lat_e5, gps.lon_e5, s->lat, s->lon) + 500) / 1000;
		if (km > 9999) km = 9999;
		const int b = geo_bearing_e5(gps.lat_e5, gps.lon_e5, s->lat, s->lon);
		char t[40]; int n = 0;
		char d[6]; int nd = 0; do { d[nd++] = (char)('0' + km % 10); km /= 10; } while (km);
		while (nd) t[n++] = d[--nd];
		t[n++] = ' '; t[n++] = 'k'; t[n++] = 'm'; t[n++] = ' ';
		for (const char *c = rosa8[((b + 22) / 45) & 7]; *c; c++) t[n++] = *c;
		t[n] = 0;
		copia(m->v.pop.l2, t, sizeof m->v.pop.l2);
	} else copia(m->v.pop.l2, s->texto, sizeof m->v.pop.l2);
	m->v.pop.ms = ms;
}
static void ver_alerta(mando_t *m)
{
	const alerta_t a = m->al.a[0];
	uint8_t ix[NDSC > NB406 ? NDSC : NB406];
	alerta_cierra(&m->al, m->aprs.s);
	switch (a.tipo) {
	case AL_DSC: {
		const int n = lista_dsc(ix);
		ir(m, P_DSC);
		for (int i = 0; i < n; i++) { char b[16]; *dsc_mmsi(b, dsc_ship(&dsc_list[ix[i]].c)) = 0; if (!strcmp(b, a.clave)) { dsc_nombre(ix[i], m->v.elegida); ir(m, P_DSC1); break; } }
		break;
	}
	case AL_406: ir(m, P_EPIRB); copia(m->v.elegida, a.clave, sizeof m->v.elegida); ir(m, P_EPIRB1); break;
	case AL_121: ir(m, P_BUSCAR); break;
	case AL_APRS: ir(m, P_FICHA); copia(m->v.con, a.clave, sizeof m->v.con); break;
	default: ir(m, P_SAME); break;
	}
}
static void t_alerta(mando_t *m, int k, int g, int dir)
{
	/* 0,7 s sin hacer caso: la tecla que ya iba de camino no era para esta ventana */
	if (m->al.vista_ms < 700 || dir || g != G_CORTA) return;
	if (k == T_OK) ver_alerta(m);
	else if (k == T_ATRAS) alerta_cierra(&m->al, m->aprs.s);
	else if (k == T_ALM && m->al.a[0].canal) { const int c = m->al.a[0].canal; ver_alerta(m); escuchar_canal(m, c); }
	else m->al.muda = 1;                    /* cualquier otra: que calle, pero sigue ahí */
}
static void busca_pon(mando_t *m, int en406) { memset(&m->bus, 0, sizeof m->bus); m->bus.en406 = (uint8_t)en406; }
static void busca_tic(mando_t *m, uint32_t ms)
{
	busca_t *b = &m->bus;
	const int d = m->v.dbm;
	int32_t la, lo;
	if (m->v.cual != P_BUSCAR) return;
	if (!b->hay_pico || d > b->pico) { b->hay_pico = 1; b->pico = (int16_t)d; b->pla = b->plo = 0; if (gps.fix && gps_best(&la, &lo)) { b->pla = la; b->plo = lo; } }
	b->ms = (uint16_t)(b->ms + (ms > 5000 ? 5000 : ms));
	if (b->ms < 1000) return;
	b->ms = 0;
	if (b->n == N_SENAL) { memmove(b->h, b->h + 1, sizeof b->h[0] * (N_SENAL - 1)); b->n--; }
	b->h[b->n++] = (int16_t)d;
}
/* Radio comercial, avisos de tráfico del RDS: los de esta emisora (TA) y los de otra de la misma red (EON, grupo 14B).
 * «FM traffic»: Off, Alert (lo dice) o Switch (va a esa emisora y vuelve al acabar). La lógica de WAVE-X+ (ui.c): vuelve
 * cuando el aviso, ya oído allí, se apaga, o a los 3 minutos; si se sintoniza otra cosa, se queda donde esté. */
static void dice(mando_t *m, const char *s) { if (!m->v.pregunta) aviso(m, s); }
static void trafico_fm(mando_t *m, uint32_t fm, uint32_t ms)
{
	const int ta = rds_ta(), modo = m->aj.fm_trafico;
	if (m->fm.salto) {
		if (fm != m->ta_alli) m->fm.salto = 0;
		else {
			m->ta_ms += ms;
			if (ta) m->ta_visto = 1;
			if ((m->ta_visto && !ta) || m->ta_ms > 180000u) {
				m->fm.salto = 0; m->ta_visto = 0;
				if (vfo_poner(&m->vfo, m->ta_casa)) dice(m, "BACK TO THE STATION");
			}
			m->ta_antes = (uint8_t)ta;
			return;
		}
	}
	if (!fm) { m->ta_antes = m->alarma_antes = 0; (void)rds_on_traffic(); return; }
	if (ta && !m->ta_antes && modo) dice(m, "TRAFFIC NEWS");
	m->ta_antes = (uint8_t)ta;
	{ const uint8_t al = rds_pty() == 31; if (al && !m->alarma_antes) dice(m, "RDS ALARM: EMERGENCY"); m->alarma_antes = al; }   /* tipo 31: siempre */
	const rds_on_t *o = rds_on(rds_on_traffic());
	if (!o || !modo) return;
	const uint8_t f = o->mapped ? o->mapped : o->af;        /* la frecuencia enlazada, si la ha dicho; si no, una alternativa */
	char t[28] = "TRAFFIC: ";
	int n = 9;
	int z = 8;
	while (z && o->ps[z - 1] == ' ') z--;           /* solo los espacios del final: «MAR NEWS» entero */
	for (int k = 0; k < z; k++) t[n++] = o->ps[k];
	if (f) {
		const unsigned d = 875u + f;    /* décimas de MHz */
		t[n++] = ' ';
		if (d >= 1000) t[n++] = '1';
		t[n++] = (char)('0' + d / 100 % 10); t[n++] = (char)('0' + d / 10 % 10); t[n++] = '.'; t[n++] = (char)('0' + d % 10);
	}
	t[n] = 0;
	dice(m, t);
	if (modo == 2 && f && vfo_poner(&m->vfo, 87500000u + f * 100000u)) {
		m->ta_casa = fm; m->ta_alli = 87500000u + f * 100000u; m->ta_ms = 0; m->ta_visto = 0; m->fm.salto = 1;
	}
}
static int oida(mando_t *m, const uint8_t *f, int len, int de, uint16_t tono10);

static void decodifica(mando_t *m, uint32_t ms)         /* lo que han sacado los decodificadores */
{
	int k;
	same_msg_t q;
	if (m->s != m->aprs.s) { m->s = m->aprs.s; dsc_tick_s(m->s); b406_tick_s(m->s); }
	{ uint8_t f[AX25_MAX]; int n; const uint16_t vat = tonefind.kind == 1 && tonefind.share >= 10 ? tonefind.value : 0;
	  while ((n = modem_saca(f, sizeof f)) > 0) (void)oida(m, f, n, 2, vat); }  /* lo que ha leído el módem del procesador; vat: CTCSS medido (Voice Alert) */
	if ((k = dsc_new()) >= 0 && k < ndsc) alerta_dsc(m, &dsc_list[k]);
	if ((k = b406_new()) >= 0 && k < nb406) alerta_406(m, &b406_list[k]);
	if (same_poll(&q)) alerta_same(m, &q);
	if (m->v.oir_canal) {
		if (m->v.cual != P_DSC && m->v.cual != P_DSC1) m->v.oir_canal = 0;
		else if (m->v.abierto) m->callado_ms = 0;
		else if ((m->callado_ms += ms) >= 300000u) m->v.oir_canal = 0;         /* cinco minutos callado: al 70 */
	}
	const uint32_t fm = m->sint.modo == M_WFM ? m->sint.hz : 0;     /* otra emisora comercial: su RDS, desde cero */
	if (fm != m->fm_puesta) { m->fm_puesta = fm; rds_reset(); }
	trafico_fm(m, fm, ms);
	const uint32_t hz = m->sint.dec == DEC_VOR ? m->sint.hz : 0;    /* si se va a otra cosa, vuelve a empezar */
	if (hz != m->vor_puesto) { m->vor_puesto = hz; m->vor_leido = 0; m->v.faro.hay = 0; if (hz) { vor_inicio(); vorid_inicio(); } }
	if (vorid.estado != VID_SEGURO) m->v.faro.hay = 0;
	else if (vorid.n != m->vor_leido) { int32_t la = 0, lo = 0; const int hay = gps_best(&la, &lo); m->vor_leido = vorid.n; faros_busca(hz, vorid.id, hay, la, lo, &m->v.faro); }
}
/* SCOPE solo tiene memoria mientras se ve: al entrar (también al volver de un menú) se abre de nuevo, donde estaba */
void (*mando_turno)(void);
static void scope_abre(mando_t *m, uint32_t hz)
{
	if (mando_turno) mando_turno();
	memset(m->bar, 0, sizeof *m->bar);
	m->bar->vano = m->bar_vano; m->bar->max = m->bar_max & 1; m->bar->fija = m->bar_fija & 1;
	barrido_abre(m->bar, hz, m->vfo.mem, m->vfo.n_mem);
	m->bar_hz = m->bar->centro; m->bar_vivo = 1;
}
static void scope_al_dia(mando_t *m)
{
	if (m->v.cual != P_SCOPE) { m->bar_vivo = 0; return; }
	if (!m->bar_vivo) scope_abre(m, m->bar_hz ? m->bar_hz : vfo_ahora(&m->vfo)->hz);
	m->bar_hz = m->bar->centro; m->bar_vano = m->bar->vano; m->bar_max = m->bar->max; m->bar_fija = m->bar->fija;
}
static sintonia_t sint_scope(mando_t *m)        /* barre punto a punto, callado; al escuchar, se queda en la marca */
{
	barrido_t *b = m->bar;
	uint32_t hz = barrido_hz(b, b->marca);
	const int ba = banda_de(hz);
	sintonia_t s = { hz, ba >= 0 && banda(ba)->modo == M_AM ? M_AM : M_FM, DEC_NADA, !b->oye, 0, 0 };
	for (int k = 0; k < BAR_N && barrido_pide(b, &hz); k++) {
		if (receptor_de(hz, M_FM) == RX_BK4819) return (sintonia_t){ hz, M_FM, DEC_NADA, 1, 1, 0 };
		barrido_nivel(b, hz, -200);     /* el hueco de 620 a 840 MHz: sin medir */
	}
	return s;
}
static void sintoniza(mando_t *m, uint32_t ms)
{
	const vista_t *v = &m->v;
	const canal_t *c = vfo_ahora(&m->vfo);
	sintonia_t s = { c->hz, c->modo, nav_de(c) ? DEC_VOR : DEC_NADA, 0, 0, 0 };
	int solo = 1, leyendo = 0;
	if (c->modo == M_APRS) switch (modem_de(m->aj.modem, c->hz)) {
	case MD_AFSK1200: s.dec = DEC_APRS12; break;                    /* además del CMX868, que va por su cuenta */
	case MD_HF300: s.modo = M_USB; s.dec = DEC_APRS300; break;
	case MD_FSK4800: s.dec = DEC_APRS48; break;
	case MD_FSK9600: s.dec = DEC_APRS96; break;
	case MD_NADA: s.modo = M_FM; break;                             /* sin módem: se oye como FM */
	default: break;
	}
	switch (v->cual) {
	case P_DSC: case P_DSC1:
		if (v->oir_canal) s = (sintonia_t){ dsc_ch_hz(v->oir_canal), M_FM, DEC_NADA, 0, 0, 0 };
		else if (v->dsc_banda) s = (sintonia_t){ dschf_dial(dschf_hz[(v->dsc_banda - 1) % DSCHF_N]), M_USB, DEC_DSCHF, 1, 0, 0 };     /* onda media y corta: el centro de los tonos en 1700 Hz */
		else s = gu_sint[GU_DSC];
		break;
	case P_EPIRB: case P_EPIRB1: s = gu_sint[GU_406]; break;
	case P_BUSCAR: if (m->bus.en406) s = gu_sint[GU_406]; else s = (sintonia_t){ 121500000u, M_AM, DEC_121, 0, 0, 0 }; break;
	case P_SAME: s = (sintonia_t){ noaa_hz[m->esc.same_canal], M_FM, DEC_SAME, 0, 0, 0 }; break;
	case P_OPERACION: solo = nav_de(c) != NAV_NO || m->scan.dir; break;      /* en SCAN, sin guardias de por medio */           /* la identificación y el radial piden escucha seguida */
	case P_SAT1: if (m->pas.hay && m->pas.bajada && m->pas.ahora.el > 0) s = (sintonia_t){ m->pas.bajada, M_FM, DEC_NADA, 0, 0, 0 }; else solo = 0; break;
	case P_SCOPE: s = sint_scope(m); break;
	case P_FM: s.busca = m->fm.busca; break;
	case P_DIAG: break;     /* escucha seguida: se mide lo del VFO, sin guardias */
	default: solo = 0; break;
	}
	switch (m->sint.dec) { case DEC_APRS12: case DEC_APRS300: case DEC_APRS48: case DEC_APRS96: leyendo = modem_ocupado(); break; case DEC_DSC: leyendo = dsc_busy(); break; case DEC_DSCHF: leyendo = dschf_ocupado(); break; case DEC_406: leyendo = b406_busy(); break; case DEC_SAME: leyendo = same_busy(); break; default: break; }
	m->sint = escucha_tic(&m->esc, &s, solo, m->aj.guardia, ms, v->abierto, leyendo, v->dbm);
}
void mando_senal(mando_t *m, int dbm, int abierto) { if (!m->esc.mira) m->v.dbm = dbm; m->v.abierto = abierto != 0; }
int mando_nivel(mando_t *m, uint32_t hz, int dbm)
{
	if (m->v.cual != P_SCOPE || !m->sint.mide) return 0;
	const int fin = barrido_nivel(m->bar, hz, dbm < -199 ? -199 : dbm);
	m->sint = sint_scope(m);        /* el punto siguiente, sin esperar al tic */
	return fin;
}
void mando_emisora(mando_t *m, uint32_t hz)
{
	if (m->v.cual != P_FM || !m->fm.busca) return;
	m->fm.busca = 0;
	if (!hz || !vfo_poner(&m->vfo, hz)) aviso(m, "NO STATION FOUND");
}
sintonia_t mando_sintonia(const mando_t *m) { return m->sint; }
uint16_t mando_tono(const mando_t *m)
{
	const uint16_t a = alerta_tono(&m->al);
	if (!a && m->cw.suena) return sonido_nota_hz(m->aj.son.cw_tono);      /* la nota de «CW pitch» */
	if (a || !m->bus.pita || m->v.cual != P_BUSCAR || m->v.dbm < -120 || m->bus.ms % 400 >= 60) return a;
	const int f = 400 + (m->v.dbm + 120) * 18;      /* más agudo, más cerca */
	return (uint16_t)(f > 2200 ? 2200 : f);
}

/* ---- mapa y hombre al agua ---- */
static int en_mapa(const mando_t *m, uint8_t ix[N_EST], uint32_t d[N_EST])     /* las que tienen posición, la más cercana primero */
{
	const bcn_cfg_t *b = &m->aprs.bcn.cfg;
	int32_t la = b->lat_e5, lo = b->lon_e5;
	int k = 0;
	if (!b->a_mano && !gps_best(&la, &lo)) return 0;
	const int n = est_orden(&m->aprs.est, ORD_DIST, 1, la, lo, ix);
	for (int i = 0; i < n; i++) {
		const estacion_t *e = &m->aprs.est.e[ix[i]];
		if (e->lat == APRS_NOPOS) continue;
		ix[k] = ix[i]; d[k++] = geo_metres_e5(la, lo, e->lat, e->lon);
	}
	return k;
}
static void abrir_mapa(mando_t *m)
{
	uint8_t ix[N_EST];
	uint32_t d[N_EST];
	const int n = en_mapa(m, ix, d);
	ir(m, P_MAPA);
	uint32_t lejos_m = n ? d[(n * 3 + 3) / 4 - 1] : 0;      /* un alcance en el que quepan tres de cada cuatro */
	int32_t la, lo;
	if (m->aj.mob && gps_best(&la, &lo)) lejos_m = geo_metres_e5(la, lo, m->aj.mob_lat, m->aj.mob_lon) + 1;         /* o el hombre al agua */
	if (lejos_m) {
		int a = 0;
		while (a < n_alcances - 1 && alcance_m[a] < lejos_m) a++;
		m->v.alcance = (uint8_t)a;
	}
}
static void hombre_al_agua(mando_t *m)
{
	if (m->aj.mob) { pregunta(m, "END THE MOB?", PR_MOB); return; }
	if (!gps_best(&m->aj.mob_lat, &m->aj.mob_lon)) { aviso(m, "NO POSITION TO MARK"); return; }
	const int vieja = !gps.fix;
	m->aj.mob = 1; m->aj.mob_h = gps.hour; m->aj.mob_m = gps.minute;
	m->v.mob_s = m->aprs.s + 1;
	cambiado(m); pon_mob(m); casa(m); ir(m, P_BRUJULA);
	aviso(m, vieja ? "MOB: LAST KNOWN PLACE" : "MOB MARKED");
}

/* ---- ajustes ---- */
static const ajuste_t *ajuste_sel(const mando_t *m)
{
	uint8_t ix[64];
	const int n = m->v.cual == P_BUSCA ? aj_busca(m->v.busca, ix, 64) : aj_en_grupo(m->v.grupo, ix, 64);
	return m->v.sel < n ? &ajuste[ix[m->v.sel]] : 0;
}
static void cambia_ajuste(mando_t *m, const ajuste_t *j, int dir)
{
	int x = aj_lee(&m->aj, vfo_ahora(&m->vfo), j->id);
	for (;;) {                      /* da la vuelta; en las teclas se saltan las funciones que aún no están */
		x += dir;
		if (x > j->max) x = j->min;
		if (x < j->min) x = j->max;
		if (j->id < AJ_ALARMA || j->id > AJ_P4 || x == FN_NADA || fn_hecha(x)) break;
	}
	aj_pon(&m->aj, vfo_ahora(&m->vfo), j->id, x);
	refleja(m);                     /* el tema y lo demás se ven mientras se elige */
}
static void abre_ajuste(mando_t *m, const ajuste_t *j)
{
	int max;
	if (!j) return;                 /* nada elegido (lista vacía): no hay qué abrir */
	switch (j->tipo) {
	case AJ_TEXTO: {
		const char *t = aj_texto(&m->aj, j->id, &max);
		ir(m, P_ESCRIBIR);
		m->escribe = ES_AJUSTE; m->id_texto = j->id; m->v.titulo = j->nombre;
		editor_inicio(&m->ed, max, t);
		if (j->id >= AJ_MMSI1 && j->id <= AJ_CONDADO) m->ed.modo = ED_CIFRAS;
		break;
	}
	case AJ_ACCION: if (j->id == AJ_ACERCA) ir(m, P_ACERCA); else pregunta(m, "ERASE ALL SETTINGS?", PR_FABRICA); break;
	default: m->antes = (int16_t)aj_lee(&m->aj, vfo_ahora(&m->vfo), j->id); m->v.edita = 1; break;
	}
}

/* ---- funciones ---- */
void mando_funcion(mando_t *m, int f)
{
	vista_t *v = &m->v;
	if (f == FN_NADA || f >= N_FN) return;
	if (!fn_hecha(f)) { aviso(m, "NOT READY YET"); return; }
	switch (f) {
	case FN_BCN: { const canal_t *cb = vfo_ahora(&m->vfo);
		if (cb->modo == M_APRS && !modem_emite(modem_de(m->aj.modem, cb->hz))) { aviso(m, "THIS MODEM ONLY RECEIVES"); break; }
		const permiso_t pd = datos_permiso(m);
		if (v->tx_abierta && pd != TX_SI) { aviso(m, tx_motivo(pd, TX_DATOS)); break; }         /* ahí no saldría: se dice por qué */
		const bcn_espera_t e = aprs_baliza_ya(&m->aprs, v->tx_abierta); aviso(m, e == BCN_LISTA ? "BEACON ON ITS WAY" : baliza_motivo(e)); break; }
	case FN_MSG: ir(m, P_MENSAJES); break;
	case FN_SLIST: ir(m, P_ESTACIONES); v->solo_wx = 0; break;
	case FN_WX: ir(m, P_ESTACIONES); v->solo_wx = 1; break;
	case FN_BEACON: ir(m, P_BALIZA); break;
	case FN_MAP: abrir_mapa(m); break;
	case FN_MOB: hombre_al_agua(m); break;
	case FN_WRITE: pedir_destino(m); break;
	case FN_GOTO: case FN_COMPASS: ir(m, P_BRUJULA); if (f == FN_GOTO) otro_destino(m, 1); break;
	case FN_AB: vfo_cambiar(&m->vfo); casa(m); break;
	case FN_BAND: vfo_banda(&m->vfo, 1); casa(m); break;
	case FN_MODE: vfo_modo(&m->vfo, 1); casa(m); break;
	case FN_SCAN: casa(m); mando_scan(m, m->scan.dir ? 0 : 1); break;
	case FN_VFOMR: if (m->vfo.n_mem) { vfo_mr(&m->vfo); casa(m); } else aviso(m, "NO MEMORIES"); break;
	case FN_STEP: case FN_TONE: case FN_OFFSET: case FN_SQL: {
		uint8_t ix[64];
		const int id = f == FN_STEP ? AJ_PASO : f == FN_TONE ? AJ_TONO : f == FN_SQL ? AJ_SQL : AJ_DESPL, gr = f == FN_STEP || f == FN_SQL ? GR_RADIO : GR_FM, n = aj_en_grupo(gr, ix, 64);
		ir(m, P_GRUPO); v->grupo = (uint8_t)gr;
		for (int i = 0; i < n; i++) if (ajuste[ix[i]].id == id) v->sel = (uint8_t)i;
		abre_ajuste(m, ajuste_sel(m));
		break;
	}
	case FN_WATCH: ir(m, P_GUARDIA); break;
	case FN_DSC: ir(m, P_DSC); break;
	case FN_EPIRB: ir(m, P_EPIRB); break;
	case FN_SAME: ir(m, P_SAME); break;
	case FN_SAT: ir(m, P_SAT); break;
	case FN_SCOPE: {
		const uint32_t hz = vfo_ahora(&m->vfo)->hz;
		if (receptor_de(hz, M_FM) != RX_BK4819) { aviso(m, "SCOPE: FROM 18 MHz UP"); break; }
		if (v->cual != P_SCOPE) { ir(m, P_SCOPE); scope_abre(m, hz); }
		break;
	}
	case FN_FM:             /* la radio comercial tiene su pantalla; al salir, el VFO vuelve a donde estaba */
		if (v->cual == P_FM) { atras(m); break; }      /* la misma tecla la cierra */
		if (!m->fm_dentro) { m->fm_dentro = 1; m->fm_lado = m->vfo.activo; m->fm_antes = *vfo_ahora(&m->vfo); }
		if (vfo_ahora(&m->vfo)->modo != M_WFM) vfo_poner(&m->vfo, 98000000u);
		memset(&m->fm, 0, sizeof m->fm);
		ir(m, P_FM);
		break;
	case FN_AIR: vfo_poner(&m->vfo, 121500000u); casa(m); break;
	case FN_MARINE: vfo_poner(&m->vfo, 156800000u); casa(m); break;
	case FN_GPS: ir(m, P_GPS); break;
	case FN_ALT: ir(m, P_ALTURA); break;
	case FN_CLOCK: ir(m, P_RELOJ); break;
	case FN_NUP: m->aj.rumbo_arriba ^= 1; cambiado(m); if (m->v.cual != P_MAPA) ir(m, P_BRUJULA); break;
	case FN_SETTINGS: ir(m, P_AJUSTES); break;
	case FN_SETAPRS: ir(m, P_GRUPO); v->grupo = GR_APRS; break;
	case FN_KEYS: ir(m, P_GRUPO); v->grupo = GR_TECLAS; break;
	case FN_SEARCH: ir(m, P_BUSCA); v->busca[0] = 0; break;
	case FN_THEME: m->aj.tema = (uint8_t)((m->aj.tema + 1) % N_TEMAS); cambiado(m); break;
	case FN_LOCK: v->bloqueo = 1; aviso(m, "LOCKED: HOLD *"); if (v->cual == P_FMENU) atras(m); break;
	case FN_ABOUT: ir(m, P_ACERCA); break;
	case FN_DIAG: ir(m, P_DIAG); break;
	case FN_MENU: if (v->cual != P_FMENU) { ir(m, P_FMENU); v->fpag = 0; } break;        /* siempre por la misma: "F y número" es fijo */
	default: break;
	}
}

/* ---- pantallas ---- */
static void mueve(uint8_t *s, int n, int dir) { if (n > 0) *s = (uint8_t)((*s >= n ? n - 1 : *s) + n + dir) % (uint8_t)n; }
static void t_operacion(mando_t *m, int k, int g, int dir)
{
	vfo_t *f = &m->vfo;
	if (dir) { vfo_girar(f, dir); return; }
	if (g != G_CORTA) return;
	if (k <= T_9) { if (vfo_tecla(f, (char)('0' + k)) < 0) aviso(m, "OUT OF RANGE"); return; }
	if (f->n_tecleo) {
		const char c = k == T_AST ? '<' : k == T_ALM ? '.' : k == T_OK ? 'E' : k == T_ATRAS ? 'X' : 0;
		if (c && vfo_tecla(f, c) < 0) aviso(m, "OUT OF RANGE");
		return;
	}
	if (k == T_OK) mando_funcion(m, FN_MENU);
	else mando_funcion(m, k == T_AST ? FN_MODE : k == T_ALM ? FN_VFOMR : FN_AB);
}
static void t_escribir(mando_t *m, int k, int g, int dir)
{
	vista_t *v = &m->v;
	if (dir) { mueve(&v->boton, 3, dir); if (v->boton == 1 && m->escribe != ES_MENSAJE) mueve(&v->boton, 3, dir); return; }
	if (k == T_AST && g == G_LARGA) { editor_inicio(&m->ed, m->ed.max, ""); return; }
	if (g != G_CORTA) return;
	if (k <= T_9) editor_tecla(&m->ed, (char)('0' + k));
	else if (k == T_AST) editor_tecla(&m->ed, '<');
	else if (k == T_ALM) editor_tecla(&m->ed, '*');
	else if (k == T_ATRAS) atras(m);
	else if (v->boton == 0) enviar(m);
	else if (v->boton == 2) { editor_inicio(&m->ed, m->ed.max, ""); v->boton = 0; }
	else { apila(m); pon(m, P_RAPIDOS); }
}
static void t_ajustes(mando_t *m, int k, int dir)
{
	vista_t *v = &m->v;
	uint8_t ix[64];
	const ajuste_t *j = ajuste_sel(m);
	if (v->edita && j) {
		if (k == T_AST) dir = -1;
		if (k == T_ALM) dir = 1;
		if (dir) cambia_ajuste(m, j, dir);
		else if (k == T_OK) { v->edita = 0; cambiado(m); }
		else if (k == T_ATRAS) { aj_pon(&m->aj, vfo_ahora(&m->vfo), j->id, m->antes); v->edita = 0; refleja(m); }
		return;
	}
	if (v->cual == P_BUSCA) {
		const unsigned n = (unsigned)strlen(v->busca);
		if (dir) mueve(&v->sel, aj_busca(v->busca, ix, 64), -dir);
		else if (k <= T_9 && k >= T_0) { if (n < sizeof v->busca - 1) { v->busca[n] = (char)('0' + k); v->busca[n + 1] = 0; v->sel = 0; } }
		else if (k == T_AST) { if (n) v->busca[n - 1] = 0; v->sel = 0; }
		else if (k == T_OK && j) abre_ajuste(m, j);
		return;
	}
	if (dir) mueve(&v->sel, aj_en_grupo(v->grupo, ix, 64), -dir);
	else if (k == T_AST || k == T_ALM) { v->grupo = (uint8_t)((v->grupo + (k == T_ALM ? 1 : N_GRUPOS - 1)) % N_GRUPOS); v->sel = 0; }
	else if (k == T_OK && j) abre_ajuste(m, j);
}
static void t_fmenu(mando_t *m, int k, int g, int dir)
{
	vista_t *v = &m->v;
	if (dir) { v->fpag = (uint8_t)((v->fpag + 4 + (dir < 0 ? 1 : 3)) % 4); return; }
	const int i = k >= T_1 && k <= T_9 ? k - T_1 : k == T_AST ? 9 : k == T_0 ? 10 : k == T_ALM ? 11 : -1;
	if (v->asigna) {
		if (k >= T_1 && k <= T_4) { m->aj.programa[k - T_1] = v->asigna; cambiado(m); aviso(m, "KEY ASSIGNED"); }
		v->asigna = 0;
		return;
	}
	if (i >= 0) {
		const int f = fn_pagina[v->fpag % 4][i];
		if (g == G_LARGA) { if (fn_hecha(f)) v->asigna = (uint8_t)f; else if (f) aviso(m, "NOT READY YET"); }
		else mando_funcion(m, f);
	} else if (k == T_OK) v->fpag = (uint8_t)((v->fpag + 1) % 4);
}
/* Radio comercial. Devuelve 0 si la tecla no es suya (BACK, para salir) */
static int fm_dmhz(const mando_t *m) { return (int)((m->vfo.l[m->vfo.activo].c.hz + 50000u) / 100000u); }
static int fm_ir(mando_t *m, int dmhz) { return dmhz >= 875 && dmhz <= 1080 && vfo_poner(&m->vfo, (uint32_t)dmhz * 100000u); }
static int t_fm(mando_t *m, int k, int dir)
{
	fm_radio_t *f = &m->fm;
	uint16_t *g = m->aj.fm_mem;
	int n = 0;
	while (n < FM_MEMORIAS && g[n]) n++;
	if (f->busca) { f->busca = 0; if (k == T_ATRAS || k == T_OK) return 1; }      /* cualquier tecla para la búsqueda */
	if (f->lista) {
		if (dir) mueve(&f->sel, n, -dir);
		else if (k == T_ATRAS) f->lista = 0;
		else if (k == T_AST && n) { const int i = f->sel < n ? f->sel : n - 1; memmove(&g[i], &g[i + 1], sizeof g[0] * (unsigned)(FM_MEMORIAS - 1 - i)); g[FM_MEMORIAS - 1] = 0; cambiado(m); if (f->sel && f->sel >= n - 1) f->sel--; }
		else if (k == T_OK || k <= T_9) { const int i = k == T_OK ? f->sel : (k + 9) % 10; if (i < n && fm_ir(m, g[i])) f->lista = 0; }
		return 1;
	}
	if (k <= T_9) {         /* 999 o 1011: tres cifras, o cuatro si empieza por 1 */
		if (f->n_tec < 4) { f->tec[f->n_tec++] = (char)('0' + k); f->tec[f->n_tec] = 0; }
		if (f->n_tec == (f->tec[0] == '1' ? 4 : 3)) { int d = 0; for (int i = 0; i < f->n_tec; i++) d = d * 10 + f->tec[i] - '0'; f->n_tec = 0; f->tec[0] = 0; if (!fm_ir(m, d)) aviso(m, "FROM 87.5 TO 108.0"); }
		return 1;
	}
	if (f->n_tec) { if (k == T_AST || k == T_ATRAS) f->tec[k == T_AST ? --f->n_tec : (f->n_tec = 0)] = 0; return 1; }
	if (dir) { if (!fm_ir(m, fm_dmhz(m) + dir)) fm_ir(m, dir > 0 ? 875 : 1080); }           /* da la vuelta */
	else if (k == T_OK) f->busca = 1;
	else if (k == T_AST) { f->lista = 1; f->sel = 0; for (int i = 0; i < n; i++) if (g[i] == fm_dmhz(m)) f->sel = (uint8_t)i; }
	else if (k == T_ALM) {
		int ya = 0;
		for (int i = 0; i < n; i++) if (g[i] == fm_dmhz(m)) ya = 1;
		if (ya) aviso(m, "ALREADY SAVED");
		else if (n == FM_MEMORIAS) aviso(m, "10 SAVED: DELETE ONE");
		else { g[n] = (uint16_t)fm_dmhz(m); cambiado(m); aviso(m, "STATION SAVED"); }
	} else return 0;
	return 1;
}
static void responde(mando_t *m, int si)
{
	const int q = m->v.pregunta;
	m->v.pregunta = PR_NADA; m->v.aviso[0] = 0;
	if (!si) return;
	if (q == PR_MOB) { m->aj.mob = 0; m->v.destino.hay = 0; m->v.destino.nombre[0] = 0; m->v.mob_s = 0; cambiado(m); }
	if (q == PR_BALIZA) { uint8_t ix[NB406]; const int n = lista_406(ix); if (n) b406_del(ix[donde_406(&m->v, ix, n)]); atras(m); }
	if (q == PR_FABRICA) { ajustes_fabrica(&m->aj); cambiado(m); aviso(m, "FACTORY SETTINGS"); }
	if (q == PR_BORRAR) {
		uint8_t ix[N_MSJ];
		const int n = msj_charlas(&m->aprs.msj, ix);
		if (m->v.sel < n) { char c[10]; copia(c, m->aprs.msj.m[ix[m->v.sel]].con, sizeof c); msj_borra(&m->aprs.msj, c); }
		if (m->v.sel && m->v.sel >= n - 1) m->v.sel--;
	}
}
static void tecla(mando_t *m, pulsa_t p);
void mando_tecla(mando_t *m, pulsa_t p) { tecla(m, p); scope_al_dia(m); }
static void tecla(mando_t *m, pulsa_t p)
{
	static const uint8_t disp[4] = { P_BRUJULA, P_GPS, P_ALTURA, P_RELOJ };
	vista_t *v = &m->v;
	const int k = p.tecla, g = p.gesto, dir = g == G_PASO ? k == T_SUBE ? 1 : -1 : 0;
	const int apagada = !mando_luz(m);
	m->luz_ms = 0;
	if (apagada) return;            /* con la pantalla apagada, la tecla solo la enciende */
	uint8_t ix[N_EST > N_MSJ ? N_EST : N_MSJ];
	int n;
	if (g == G_NADA || k >= N_TECLAS) return;
	if (k == T_SUBE || k == T_BAJA) {
		const int seguida = m->scan.tecla_ms < 250;     /* repetición de la misma pulsación, no una nueva */
		m->scan.tecla_ms = 0;
		if (m->scan.dir) { if (!seguida) mando_scan(m, 0); return; }
		if (g == G_LARGA) {
			if (v->cual == P_OPERACION && !m->vfo.n_tecleo && !m->al.n && !v->pregunta && !v->bloqueo) mando_scan(m, k == T_SUBE ? 1 : -1);
			return;                 /* en lo demás, mantenida sigue siendo solo la repetición */
		}
	} else if (m->scan.dir) { mando_scan(m, 0); return; }     /* cualquier otra tecla lo para, y no hace nada más */
	/* el hombre al agua no espera a nada: ni a una alerta, ni a que se desbloquee, ni a que se acabe de escribir */
	if (k >= T_LAT1 && !dir && !v->pregunta) {
		const int f = k == T_ALARMA ? m->aj.alarma[g == G_LARGA] : m->aj.lateral[k - T_LAT1][g == G_LARGA];
		if (f == FN_MOB && !(m->aj.mob && (v->bloqueo || m->al.n))) { hombre_al_agua(m); return; }
	}
	if (m->al.n) { t_alerta(m, k, g, dir); return; }                /* también con el teclado bloqueado */
	if (v->pregunta) { if (g == G_CORTA && (k == T_OK || k == T_ATRAS)) responde(m, k == T_OK); return; }
	if (m->aviso_ms) { v->aviso[0] = 0; m->aviso_ms = 0; }
	if (v->pop.ms) { v->pop.ms = 0; return; }       /* una tecla descarta la tarjeta emergente (como el pop-up de los Yaesu) */
	const int escribiendo = v->cual == P_ESCRIBIR;
	if (k == T_AST && g == G_LARGA && !escribiendo) {
		v->bloqueo ^= 1; aviso(m, v->bloqueo ? "LOCKED: HOLD *" : "UNLOCKED");
		return;
	}
	if (v->bloqueo) { aviso(m, "LOCKED: HOLD *"); return; }
	if (k == T_ATRAS && g == G_LARGA) {
		if (v->edita) { const ajuste_t *j = ajuste_sel(m); if (j) aj_pon(&m->aj, vfo_ahora(&m->vfo), j->id, m->antes); refleja(m); }
		casa(m);
		return;
	}
	if (k >= T_LAT1) {
		if (dir || v->edita || escribiendo) return;
		if (k != T_ALARMA && manipula(m)) return;          /* en telegrafía son el manipulador: mando_manipula() */
		mando_funcion(m, k == T_ALARMA ? m->aj.alarma[g == G_LARGA] : m->aj.lateral[k - T_LAT1][g == G_LARGA]);
		return;
	}
	if (v->cual == P_FMENU) {
		if (k == T_OK && g == G_LARGA) mando_funcion(m, FN_SETTINGS);
		else if (k == T_ATRAS) { if (v->asigna) v->asigna = 0; else atras(m); }
		else t_fmenu(m, k, g, dir);
		return;
	}
	if (escribiendo) { t_escribir(m, k, g, dir); return; }
	if (g == G_LARGA && !v->edita) {
		if (k == T_OK) mando_funcion(m, v->cual == P_OPERACION ? FN_SETTINGS : FN_MENU);
		else if (k >= T_1 && k <= T_4) mando_funcion(m, m->aj.programa[k - T_1]);
		return;
	}
	if (v->cual == P_OPERACION) { t_operacion(m, k, g, dir); return; }
	if (g == G_LARGA) return;
	if (k == T_ATRAS && v->oir_canal) { v->oir_canal = 0; return; }
	if (v->cual == P_FM && t_fm(m, k, dir)) return;
	if (k == T_ATRAS && !v->edita) { atras(m); return; }

	const int lado = k == T_AST ? -1 : k == T_ALM ? 1 : 0;
	switch (v->cual) {
	case P_BRUJULA: case P_GPS: case P_ALTURA: case P_RELOJ:
		if (lado) { int i = 0; while (disp[i] != v->cual) i++; v->cual = disp[(i + 4 + lado) % 4]; }
		else if (v->cual == P_BRUJULA && dir) otro_destino(m, -dir);
		else if (v->cual == P_BRUJULA && k == T_OK) { m->aj.rumbo_arriba ^= 1; cambiado(m); }
		break;
	case P_MAPA: {
		uint32_t d[N_EST];
		n = en_mapa(m, ix, d);
		if (dir) mueve(&v->sel, n, dir);
		else if (lado) { if (lado < 0 ? v->alcance > 0 : v->alcance < n_alcances - 1) v->alcance = (uint8_t)(v->alcance + lado); }
		else if (k == T_OK && n) abrir_ficha(m, &m->aprs.est.e[ix[v->sel < n ? v->sel : n - 1]]);
		break;
	}
	case P_GUARDIA:
		if (dir) mueve(&v->sel, N_GUARDIAS, -dir);
		else if (k == T_OK) { m->aj.guardia ^= (uint8_t)(1u << v->sel % N_GUARDIAS); cambiado(m); }
		else if (k == T_ALM) mando_funcion(m, v->sel == GU_DSC ? FN_DSC : v->sel == GU_406 ? FN_EPIRB : v->sel == GU_SAME ? FN_SAME : FN_MARINE);
		break;
	case P_DSC: case P_DSC1: {
		n = lista_dsc(ix);
		int i = donde_dsc(v, ix, n);
		if (dir && n) { i = (i + n - dir) % n; dsc_nombre(ix[i], v->elegida); }
		else if (v->cual == P_DSC) {
			if (k == T_OK && n) { dsc_nombre(ix[i], v->elegida); ir(m, P_DSC1); }
			else if (k == T_AST) { m->aj.canal_auto ^= 1; cambiado(m); }
			else if (k == T_ALM) { mando_funcion(m, FN_WATCH); }
			else if (k == T_0) { v->dsc_banda = (uint8_t)((v->dsc_banda + 1) % (DSCHF_N + 1)); v->oir_canal = 0; }    /* canal 70, 2187,5 ... 16 804,5 kHz */
		} else if (lado) mueve(&v->boton, 3, lado);
		else if (k == T_OK && n) {
			const dsc_call_t *c = &dsc_list[ix[i]].c;
			if (v->boton == 0) { char b[16]; *dsc_mmsi(b, dsc_ship(c)) = 0; if (c->has_pos) ir_a(m, b, c->lat_e5, c->lon_e5); else aviso(m, "NO POSITION"); }
			else if (v->boton == 1) { if (dsc_canal(c)) { const int ch = dsc_canal(c); atras(m); escuchar_canal(m, ch); } }
			else atras(m);
		}
		break;
	}
	case P_EPIRB: case P_EPIRB1: {
		n = lista_406(ix);
		int i = donde_406(v, ix, n);
		if (dir && n) { i = (i + n - dir) % n; copia(v->elegida, b406_list[ix[i]].m.hexid, sizeof v->elegida); }
		else if (v->cual == P_EPIRB) {
			if (k == T_OK && n) { copia(v->elegida, b406_list[ix[i]].m.hexid, sizeof v->elegida); ir(m, P_EPIRB1); }
			else if (k == T_ALM) { busca_pon(m, 0); ir(m, P_BUSCAR); }
		} else if (lado) mueve(&v->boton, 3, lado);
		else if (k == T_OK && n) {
			const b406_msg_t *q = &b406_list[ix[i]].m;
			if (v->boton == 0) { if (q->has_pos) ir_a(m, q->type && strlen(q->type) < 9 && q->type[0] ? q->type : "BEACON", q->lat_e5, q->lon_e5); else aviso(m, "NO POSITION"); }
			else if (v->boton == 1) { busca_pon(m, 0); ir(m, P_BUSCAR); }
			else pregunta(m, "DELETE THE BEACON?", PR_BALIZA);
		}
		break;
	}
	case P_BUSCAR:
		if (k == T_AST) busca_pon(m, !m->bus.en406);
		else if (k == T_ALM) { const uint8_t a = !m->bus.atenua, p2 = m->bus.pita; busca_pon(m, m->bus.en406); m->bus.atenua = a; m->bus.pita = p2; }      /* otra escala: lo medido ya no vale */
		else if (k == T_OK) m->bus.pita ^= 1;
		else if (k == T_0) { m->bus.hay_pico = 0; m->bus.n = 0; }
		break;
	case P_SAME:
		if (dir) mueve(&v->sel, v->n_same, -dir);
		else if (k == T_ALM) {
			uint8_t jx[64];
			const int nj = aj_en_grupo(GR_GUARDIA, jx, 64);
			ir(m, P_GRUPO); v->grupo = GR_GUARDIA;
			for (int i = 0; i < nj; i++) if (ajuste[jx[i]].id == AJ_CONDADO) v->sel = (uint8_t)i;
			abre_ajuste(m, ajuste_sel(m));
		}
		break;
	case P_SAT: {
		uint8_t jx[MAXSATS];
		n = pasos_orden(jx, pasos_jd());
		if (!n) break;
		const int i = donde_sat(v, jx, n);      /* la lista se reordena mientras se calculan los pasos: se sigue al elegido */
		if (dir) copia(v->elegida, satdefs[jx[(i + n - dir) % n]].name, sizeof v->elegida);
		else if (k == T_OK && pasos_jd() != 0) { pasos_sigue(&m->pas, jx[i]); ir(m, P_SAT1); v->pag = 0; }
		break;
	}
	case P_SAT1:
		if (dir) { const int a = m->pas.ajuste_hz + dir * 500; if (a >= -10000 && a <= 10000) { m->pas.ajuste_hz = (int16_t)a; m->pas.ms = 1000; m->pas.bajada = 0; } }
		else if (lado) v->pag = (uint8_t)((v->pag + 3 + lado) % 3);
		else if (k == T_OK && m->pas.bajada) { if (vfo_poner(&m->vfo, m->pas.bajada)) casa(m); }
		break;
	case P_SCOPE: {
		barrido_t *b = m->bar;
		const memoria_t *me = m->vfo.mem; const int nm = m->vfo.n_mem;
		if (dir) barrido_mueve(b, dir, me, nm);
		else if (lado) { const int i = b->marca + lado; if (i >= 0 && i < BAR_N) b->marca = (uint8_t)i; }
		else if (k == T_1 || k == T_3) { if (!barrido_vano(b, k == T_3 ? 1 : -1, me, nm)) aviso(m, k == T_3 ? "WIDEST SPAN" : "NARROWEST SPAN"); }
		else if (k == T_2) { b->oye ^= 1; b->pausa = 0; if (!b->oye) b->i = 0; }
		else if (k == T_4 || k == T_6) { if (!barrido_salta(b, k == T_6 ? 1 : -1)) aviso(m, "NO OTHER SIGNAL"); }
		else if (k == T_5) { const uint32_t hz = barrido_hz(b, b->marca); b->marca = BAR_N / 2; barrido_centra(b, hz, me, nm); }
		else if (k == T_7) b->ref = (int8_t)(b->ref == b->marca ? -1 : b->marca);
		else if (k == T_8) { b->max ^= 1; barrido_borra_picos(b); aviso(m, b->max ? "PEAKS ARE KEPT" : "PEAKS FALL"); }
		else if (k == T_9) { b->fija ^= 1; aviso(m, b->fija ? "SCALE -130 TO -40 dBm" : "SCALE FOLLOWS THE NOISE"); }
		else if (k == T_0) { if (b->oye) b->oye = 0; else b->pausa ^= 1; b->i = 0; }
		else if (k == T_OK) { if (vfo_poner(&m->vfo, barrido_hz(b, b->marca))) casa(m); }
		break;
	}
	case P_BALIZA:
		if (dir) { m->aj.bcn.modo = (uint8_t)((m->aj.bcn.modo + N_BCN - dir) % N_BCN); cambiado(m); }
		else if (k == T_OK) mando_funcion(m, FN_BCN);
		else if (k == T_ALM) mando_funcion(m, FN_SETAPRS);
		break;
	case P_ESTACIONES:
		n = lista_est(v, ix);
		if (dir) mueve(&v->sel, n, -dir);
		else if (lado) { v->orden = (uint8_t)((v->orden + N_ORD + lado) % N_ORD); v->sel = 0; }
		else if (k == T_OK && n) abrir_ficha(m, &m->aprs.est.e[ix[v->sel < n ? v->sel : n - 1]]);
		break;
	case P_FICHA: {
		const estacion_t *e = elegida(m);
		if (dir) {              /* la siguiente, en el orden de la lista */
			int i = 0;
			n = lista_est(v, ix);
			while (i < n && &m->aprs.est.e[ix[i]] != e) i++;
			if (n) { e = &m->aprs.est.e[ix[i == n ? 0 : (i + n - dir) % n]]; copia(v->con, e->call, sizeof v->con); v->con_obj = (e->fl & EST_OBJ) != 0; }
		} else if (lado) { mueve(&v->boton, 3, lado); if (v->boton == 1 && v->con_obj) mueve(&v->boton, 3, lado); }
		else if (k == T_OK && e) {
			if (v->boton == 0) { if (fijar_destino(m, e)) ir(m, P_BRUJULA); }
			else if (v->boton == 1) { if (!(e->fl & EST_OBJ)) abrir_charla(m, e->call); }
			else for (int i = 0; i < m->aprs.est.n; i++) if (&m->aprs.est.e[i] == e) m->aprs.est.e[i].fl ^= EST_FAV;
		}
		break;
	}
	case P_MENSAJES:
		n = msj_charlas(&m->aprs.msj, ix);
		if (dir) mueve(&v->sel, n, -dir);
		else if (lado) mueve(&v->boton, n ? 3 : 2, lado);
		else if (k == T_OK) {
			if (v->boton == 1 || !n) pedir_destino(m);
			else if (v->boton == 0) abrir_charla(m, m->aprs.msj.m[ix[v->sel < n ? v->sel : n - 1]].con);
			else pregunta(m, "DELETE THE CHAT?", PR_BORRAR);
		}
		break;
	case P_CHARLA: {
		int ult = -1, hay = 0;
		for (int i = 0; i < m->aprs.msj.n; i++) if (!strcmp(m->aprs.msj.m[i].con, v->con)) { ult = i; hay++; }
		if (dir) { if (dir > 0 && v->desliza + 1 < hay) v->desliza++; else if (dir < 0 && v->desliza) v->desliza--; }
		else if (lado) mueve(&v->boton, 3, lado);
		else if (k == T_OK) {
			if (v->boton == 0) escribir_mensaje(m, v->con, "");
			else if (v->boton == 1) { char c[10]; copia(c, v->con, sizeof c); escribir_mensaje(m, c, ""); apila(m); pon(m, P_RAPIDOS); }
			else if (ult >= 0) {
				const int s = m->aprs.msj.m[ult].estado;
				if (s == MSJ_ESPERA || s == MSJ_ENVIADO) msj_para(&m->aprs.msj, ult); else msj_otra_vez(&m->aprs.msj, ult, m->aprs.s);
			}
		}
		break;
	}
	case P_RAPIDOS:
		if (dir) mueve(&v->sel, n_rapidos, -dir);
		if ((k >= T_1 && k <= T_9 && k - T_1 < n_rapidos) || k == T_OK) {
			const int i = k == T_OK ? v->sel : k - T_1;
			atras(m);
			editor_inicio(&m->ed, m->ed.max, textos_rapidos[i]);
		}
		break;
	case P_AJUSTES:
		if (dir) mueve(&v->sel, N_GRUPOS + 1, -dir);
		else if (k == T_OK) { const int i = v->sel; if (!i) mando_funcion(m, FN_SEARCH); else { ir(m, P_GRUPO); v->grupo = (uint8_t)(i - 1); } }
		else if (k <= T_9) { mando_funcion(m, FN_SEARCH); v->busca[0] = (char)('0' + k); v->busca[1] = 0; }
		break;
	case P_GRUPO: case P_BUSCA: t_ajustes(m, k, dir); break;
	default: if (k == T_OK) atras(m); break;
	}
}
void mando_ptt(mando_t *m)
{
	if (manipula(m)) aviso(m, "CW: KEY WITH SIDE 1 / 2");      /* como en el DM-32: la PTT no manipula */
	else if (!m->v.tx_abierta) aviso(m, "TX LOCKED");
}
cw_estado_t mando_manipula(mando_t *m, uint32_t ms, int lat1, int lat2)
{
	if (!manipula(m)) { if (m->cw.tx || m->cw.abajo) cw_suelta(&m->cw); return CW_RX; }
	const permiso_t p = tx_permiso(vfo_ahora(&m->vfo)->hz, CW_ANCHO, TX_CW);
	const int antes = m->cw.abajo;
	const cw_estado_t e = cw_tic(&m->cw, &m->aj.cw, ms, lat1, lat2, m->v.tx_abierta && p == TX_SI);
	if (m->cw.abajo && !antes && e == CW_RX && !m->aj.cw.practica) aviso(m, p != TX_SI ? tx_motivo(p, TX_CW) : "TX LOCKED");
	return e;
}
/* de: 1 el CMX868, 2 el procesador. La misma trama por los dos caminos es una; por el mismo camino dos veces, son dos */
void (*mando_al_oir)(const uint8_t *f, int len);
static int oida(mando_t *m, const uint8_t *f, int len, int de, uint16_t tono10)
{
	const uint16_t fcs = ax25_fcs(f, len);
	const int n = (int)(sizeof m->oidas / sizeof m->oidas[0]);
	for (int i = 0; i < n; i++) if (m->oidas[i].de && m->oidas[i].de != de && m->oidas[i].fcs == fcs && m->oidas[i].len == len && m->reloj_ms - m->oidas[i].ms <= MODEM_DOBLE_MS) { m->oidas[i].de = 0; return 0; }
	memmove(&m->oidas[1], &m->oidas[0], sizeof m->oidas[0] * (size_t)(n - 1));
	m->oidas[0].fcs = fcs; m->oidas[0].len = (uint16_t)len; m->oidas[0].ms = m->reloj_ms; m->oidas[0].de = (uint8_t)de;
	const int r = aprs_oida(&m->aprs, f, len);
	if (mando_al_oir) mando_al_oir(f, len);
	if (r == APRS_EMERGENCIA) alerta_aprs(m);
	if (m->aprs.bcn.cfg.fav_ring) alerta_fav(m);
	if (m->aprs.bcn.cfg.rng_km) alerta_cerca(m);
	if (m->aprs.bcn.cfg.voice_alert) alerta_va(m, tono10);
	if (m->aprs.bcn.cfg.popup) pop_rx(m, r);        /* tarjeta emergente de RX, coloreada por clase (la emergencia ya tiene su alerta) */
	return r;
}
int mando_oida(mando_t *m, const uint8_t *f, int len) { return oida(m, f, len, 1, 0); }
int mando_oida_tono(mando_t *m, const uint8_t *f, int len, uint16_t tono10) { return oida(m, f, len, 1, tono10); }  /* Voice Alert: tono10 = CTCSS medido de la recepción, 0 si no se sabe */
int mando_luz(const mando_t *m) { const int t = aj_luz_ms(&m->aj); return !t || m->luz_ms < (uint32_t)t || m->al.n; }      /* una alerta la enciende */
int mando_luz_teclas(const mando_t *m) { return m->aj.luz_teclas == 1 || (m->aj.luz_teclas == 2 && mando_luz(m)); }
int mando_tic(mando_t *m, uint32_t ms, uint8_t *t, int max)
{
	scope_al_dia(m);
	if (m->luz_ms < 0x7FFFFFFFu) m->luz_ms += ms;
	if (m->al.n) m->luz_ms = 0;
	if (m->aviso_ms) { if (m->aviso_ms <= ms) { m->aviso_ms = 0; m->v.aviso[0] = 0; } else m->aviso_ms = (uint16_t)(m->aviso_ms - ms); }
	if (m->v.pop.ms && m->v.pop.ms != 60000) m->v.pop.ms = m->v.pop.ms <= ms ? 0 : (uint16_t)(m->v.pop.ms - ms);   /* Hold (60000): no caduca solo */
	m->reloj_ms += ms;
	editor_tic(&m->ed, ms);
	altura_tic(&m->alt, ms);
	if (mando_region(m) != m->v.region) refleja(m);         /* ha llegado la posición, o se ha cruzado de región */
	m->rastro_ms = (uint16_t)(m->rastro_ms + (ms > 5000u ? 5000u : ms));
	if (m->rastro_ms >= 5000u) { m->rastro_ms = 0; rastro_tic(&m->rastro); }
	seguir_destino(m);
	alerta_tic(&m->al, ms);
	decodifica(m, ms);
	if (m->v.cual == P_SAT || m->v.cual == P_SAT1) {
		const bcn_cfg_t *b = &m->aprs.bcn.cfg;
		int32_t la = b->lat_e5, lo = b->lon_e5;
		if (b->a_mano || gps_best(&la, &lo)) pasos_tic(&m->pas, ms, la, lo);
	}
	busca_tic(m, ms);
	scan_tic(m, ms);
	{       /* ARS: al cambiar de frecuencia en el VFO, en FM, el desplazamiento de un repetidor de la región; fuera, símplex.
		 * Solo al cambiar: lo que se ponga a mano en esa frecuencia se respeta */
		canal_t *c = vfo_ahora(&m->vfo);
		if (c->hz != m->ars_hz) {
			m->ars_hz = c->hz;
			int32_t d;
			if (m->aj.ars && !m->vfo.l[m->vfo.activo].mr && c->modo == M_FM) { (void)ars_despl(c->hz, &d); c->desplaza = d; }
		}
	}
	if (m->fm_dentro && m->v.cual != P_FM) {          /* se ha salido de la radio comercial: el VFO, como estaba */
		if (m->fm_antes.modo != M_WFM) m->vfo.l[m->fm_lado & 1].c = m->fm_antes;
		m->fm_dentro = 0; m->fm.busca = 0;
	}
	sintoniza(m, ms);
	if (m->v.cual == P_CHARLA) msj_leido(&m->aprs.msj, m->v.con);
	/* Solo sale algo donde el plan de la región pone datos que salen solos y la radio emite limpio; en modo APRS, además,
	 * con un módem que emita */
	const int puede = datos_permiso(m) == TX_SI;
	return aprs_tic(&m->aprs, ms, m->v.tx_abierta && puede, t, max);
}
