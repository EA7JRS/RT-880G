/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Simulador: maneja la radio solo con sus teclas y guarda cada pantalla en PPM. Uso: captura carpeta */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cwkeyer.h"
#include "demo.h"
#include "simb.h"
/* La pantalla que se apaga sola no deja ver nada en las pruebas: siempre encendida, salvo donde se prueba */
#define mando_inicio(m, ...) (mando_inicio((m), __VA_ARGS__), (m)->aj.luz = 0)

static color_t pant[ALTO][ANCHO];
static void enviar(int x, int y, int w, int h, const color_t *p, int salto, void *c)
{
	(void)c;
	for (int j = 0; j < h; j++) memcpy(&pant[y + j][x], p + j * salto, (size_t)w * sizeof *p);
}
static void guardar(const char *dir, const char *n)
{
	char r[256];
	snprintf(r, sizeof r, "%s/%s.ppm", dir, n);
	FILE *f = fopen(r, "wb");
	if (!f) { perror(r); return; }
	fprintf(f, "P6 %d %d 255\n", ANCHO, ALTO);
	for (int y = 0; y < ALTO; y++) for (int x = 0; x < ANCHO; x++) {
		const color_t c = pant[y][x];
		const unsigned char b[3] = { (unsigned char)((c >> 11) * 255 / 31), (unsigned char)((c >> 5 & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31) };
		fwrite(b, 1, 3, f);
	}
	fclose(f);
}

static mando_t m;
static refresco_t r;
static const char *dir;
static uint32_t pinta(void) { return refrescar(&r, pantalla, &m.v, enviar, 0); }
static void foto(const char *n) { pinta(); guardar(dir, n); }

/* Teclas: 0-9 * # · O OK · B BACK · u d subir y bajar · mayúscula tras ! = mantenida */
static void teclea(const char *s)
{
	static const char k[] = "0123456789*#OudBxya";
	for (; *s; s++) {
		int g = G_CORTA;
		if (*s == ' ') { m.aviso_ms = 0; m.v.aviso[0] = 0; mando_tic(&m, 1100, 0, 0); continue; }
		if (*s == '!') { g = G_LARGA; s++; }
		const char *p = strchr(k, *s);
		if (!p || !*s) { printf("tecla %c\n", *s); return; }
		if (*s == 'u' || *s == 'd') g = G_PASO;
		mando_tecla(&m, (pulsa_t){ (uint8_t)(p - k), (uint8_t)g });
	}
}
static void oye(const char *s) { uint8_t f[340]; const int n = ax25_from_tnc2(s, f, sizeof f); if (!n || !mando_oida(&m, f, n)) printf("no entra: %s\n", s); }

static uint8_t nor_[GU_FIN - GU_DATOS];
static int n_lee(uint32_t d, void *b, uint32_t n) { memcpy(b, nor_ + d - GU_DATOS, n); return 1; }
static int n_pon(uint32_t d, const void *b, uint32_t n) { memcpy(nor_ + d - GU_DATOS, b, n); return 1; }
static int n_borra(uint32_t d) { memset(nor_ + d - GU_DATOS, 0xFF, 4096); return 1; }
static int hh = 14, mi = 33, ss = 0;
static void corre(int s) { while (s--) { segundo(hh, mi, ss, 36.5477, -6.2624, 0.2, 52.0); if (++ss == 60) { ss = 0; if (++mi == 60) { mi = 0; hh = (hh + 1) % 24; } } mando_tic(&m, 1000, 0, 0); } }
static void ident_de_mentira(const char *id)
{
	int16_t x[80];
	vorid_inicio();
	for (int i = 0; i < 8000 * 30; i++) { x[i % 80] = (int16_t)(demo_ident(id, (uint32_t)i / 8) * 1500 * sin(2 * M_PI * 1020 * i / 8000)); if (i % 80 == 79) vorid_muestras(x, 80); }
}
static void vor_de_mentira(double radial)       /* 3 s de emisora */
{
	int16_t x[240];
	for (int i = 0; i < 24000 * 3; i++) { const double t = i / 24000., w = 2 * M_PI * 30; x[i % 240] = (int16_t)(8000 * (.3 * cos(w * t - radial * M_PI / 180) + .3 * cos(2 * M_PI * 9960 * t + 16 * sin(w * t)))); if (i % 240 == 239) vor_muestras(x, 240, 0); }
}
static void radio_fm(void)
{
	const mando_t antes = m;
	/* la pantalla propia */
	mando_funcion(&m, FN_FM); mando_senal(&m, -62, 1); corre(1); foto("radio_fm_espera");
	for (uint32_t k = 0; k < 7; k++) demo_rds(k, 0);
	foto("radio_fm_llegando");
	for (uint32_t k = 0; k < 420; k++) demo_rds(k, 0);
	foto("radio_fm");
	teclea("# "); teclea("10"); foto("radio_fm_tecleo"); teclea("11"); corre(1); mando_senal(&m, -71, 1); foto("radio_fm_sin_rds"); teclea("# ");
	teclea("O"); mando_tic(&m, 5, 0, 0); foto("radio_fm_busca");
	{ const sintonia_t q = mando_sintonia(&m); if (q.busca) mando_emisora(&m, demo_busca(q.hz, q.busca)); else printf("no busca\n"); }
	corre(1); teclea("# "); teclea("*"); foto("radio_fm_guardadas"); teclea("1"); corre(1); mando_senal(&m, -62, 1);
	for (uint32_t k = 0; k < 420; k++) demo_rds(k, 0);
	for (uint32_t k = 0; k < 84; k++) demo_rds(k, 1);
	foto("radio_fm_trafico");
	m.v.tema = TEMA_NOCHE; foto("radio_fm_noche"); m.v.tema = TEMA_CLARO; for (uint32_t k = 0; k < 84; k++) demo_rds(k, 0); foto("radio_fm_claro"); m.v.tema = TEMA_OSCURO;
	/* y en Operación, si se sintoniza a mano */
	teclea("!B"); corre(1); vfo_poner(&m.vfo, 98000000u); corre(1); for (uint32_t k = 0; k < 420; k++) demo_rds(k, 0); foto("operacion_fm");
	m = antes; m.aviso_ms = 0; m.v.aviso[0] = 0; rds_reset();
}
/* El módem del modo APRS: FSK 4800 en UHF, 300 bd en onda corta y el de siempre */
static void modems(void)
{
	static mando_t antes; antes = m;
	teclea("!B"); mando_tic(&m, 5, 0, 0);
	m.aj.modem = MODEM_4800; vfo_poner(&m.vfo, 432500000u); vfo_modo_poner(&m.vfo, M_APRS); mando_tic(&m, 5, 0, 0); foto("operacion_fsk4800");
	m.aj.modem = MODEM_9600; mando_tic(&m, 5, 0, 0); foto("operacion_fsk9600");
	vfo_poner(&m.vfo, 10147600u); vfo_modo_poner(&m.vfo, M_APRS); mando_tic(&m, 5, 0, 0); foto("operacion_hf300");
	m.aj.modem = MODEM_1200; vfo_poner(&m.vfo, 144800000u); vfo_modo_poner(&m.vfo, M_APRS); mando_tic(&m, 5, 0, 0); foto("operacion_aprs");
	mando_funcion(&m, FN_SETAPRS); teclea("dddddddd"); foto("ajustes_aprs_fec"); teclea("dd"); foto("ajustes_aprs_modem");
	m = antes; m.aviso_ms = 0; m.v.aviso[0] = 0;
}
static void manip(int ms, int a, int b) { while (ms--) mando_manipula(&m, 1, a, b); }
static void telegrafia(void)
{
	static mando_t antes; antes = m;
	teclea("!B"); mando_tic(&m, 5, 0, 0);
	vfo_poner(&m.vfo, 14100000u); vfo_modo_poner(&m.vfo, M_CW); mando_tic(&m, 5, 0, 0); foto("operacion_ibp");     /* baliza IBP en 20 m */
	vfo_poner(&m.vfo, 28030000u); vfo_modo_poner(&m.vfo, M_CW); m.aj.cw.manip = CWK_IAMBIC_B; cw_config(&m.aj.cw); mando_tic(&m, 5, 0, 0); foto("operacion_cw");
	m.v.tx_abierta = 1; manip(30, 0, 1); foto("operacion_cw_tx");           /* a media raya */
	manip(300, 0, 0); foto("operacion_cw_pausa");                           /* manipulador arriba, aún en transmisión */
	manip(3000, 0, 0);
	m.v.tx_abierta = 0; m.aj.cw.practica = 1; manip(30, 1, 0); foto("operacion_cw_practica");
	manip(3000, 0, 0);
	m.aj.cw.practica = 0; vfo_poner(&m.vfo, 28120000u); mando_manipula(&m, 1, 1, 0); foto("operacion_cw_fuera"); mando_manipula(&m, 1, 0, 0);
	m.aviso_ms = 0; m.v.aviso[0] = 0;
	/* en 2 m, por el mismo receptor y la misma antena; la banda lateral, solo recepción */
	vfo_poner(&m.vfo, 144050000u); vfo_modo_poner(&m.vfo, M_CW); mando_tic(&m, 5, 0, 0); foto("operacion_cw_2m");
	vfo_poner(&m.vfo, 144300000u); vfo_modo_poner(&m.vfo, M_USB); mando_tic(&m, 5, 0, 0); foto("operacion_usb_2m");
	/* la misma frecuencia en la Región 1 y en la 2 */
	vfo_poner(&m.vfo, 146520000u); vfo_modo_poner(&m.vfo, M_FM); mando_tic(&m, 5, 0, 0); foto("operacion_146_r1");
	m.aj.region = 2; mando_tic(&m, 5, 0, 0); foto("operacion_146_r2");
	bandas_region(1);
	m = antes; m.aviso_ms = 0; m.v.aviso[0] = 0; cw_config(&m.aj.cw);
}
/* Los símbolos APRS, por donde los carga la radio (simb_parte), como si llegaran del instalador */
static void simbolos_carga(void)
{
	static const flash_t nf = { n_lee, n_pon, n_borra };
	static uint8_t b[16 * 4096];
	FILE *q = fopen("datos/simbolos.dat", "rb"); const uint32_t n = q ? (uint32_t)fread(b, 1, sizeof b, q) : 0; if (q) fclose(q);
	memset(b + n, 0xFF, sizeof b - n);
	const int k = (int)((n + 4095) / 4096); int bien = 1;
	for (int i = 1; i <= k; i++) for (int p = 0; p < 4; p++) bien &= simb_parte(&nf, i % k, p, b + 4096 * (i % k) + 1024 * p);
	if (!bien || simb_inicio(&nf) < 70) { fprintf(stderr, "sin símbolos APRS\n"); exit(1); }
}
static void socorro(void)
{
	static uint8_t tle[16 + 176 * 8];
	static const flash_t nf = { n_lee, n_pon, n_borra };
	const mando_t antes = m;
	memset(nor_, 0xFF, sizeof nor_); simbolos_carga();
	teclea("!B"); m.v.dbm = -118; strcpy(m.aj.mmsi[0], "224000099"); m.aj.programa[3] = FN_WATCH; ajustes_sella(&m.aj);
	teclea("Oddd9"); corre(2); foto("dsc_vacia"); teclea("!B");
	demo_406(1); corre(40); demo_dsc_cual(2); corre(30); demo_dsc_cual(1); corre(1); m.al.vista_ms = 900; foto("alerta_llamada"); teclea("B"); corre(20);
	demo_dsc_cual(0); corre(1); demo_406(0); corre(1); m.al.vista_ms = 900; foto("alerta_dsc"); teclea("B"); m.al.vista_ms = 900; foto("alerta_406"); teclea("B"); corre(12);
	teclea("Oddd9"); foto("dsc_lista"); teclea("O"); foto("dsc_ficha"); teclea("#O"); corre(1); foto("dsc_canal"); teclea("!B");
	mando_funcion(&m, FN_EPIRB); corre(2); foto("epirb_lista"); teclea("O"); foto("epirb_ficha"); teclea("#O");
	for (int i = 0; i < 58; i++) { mando_senal(&m, -92 + (int)(16 * sin(i / 9.) + 3 * sin(i * 1.7)), 1); segundo(14, 34, i, 36.5477 - i * .00004, -6.2624 - i * .00006, 9, 230); mando_tic(&m, 1000, 0, 0); }
	an_heard.elt = 100; foto("buscar"); an_heard.elt = 0; mando_senal(&m, -118, 0); teclea("!B");
	teclea("O4"); foto("mapa_socorro"); teclea("!B");
	/* guardia */
	mando_funcion(&m, FN_WATCH); teclea("OdOdO"); teclea("!B"); for (int i = 0; i < 2500; i++) mando_tic(&m, 10, 0, 0); while (m.esc.mira) mando_tic(&m, 10, 0, 0);
	mando_funcion(&m, FN_WATCH); foto("guardia"); teclea("!B"); foto("operacion_guardia"); mando_senal(&m, -80, 1); for (int i = 0; i < 40; i++) { mando_tic(&m, 10, 0, 0); } foto("operacion_guardia_pausa"); mando_senal(&m, -118, 0); m.aj.guardia = 0;
	mando_funcion(&m, FN_SETTINGS); foto("ajustes"); teclea("uO"); foto("ajustes_guardia"); teclea("!B");
	/* SAME */
	{ static const char *const h[2] = { "ZCZC-WXR-SVR-036047-036061+0045-3591400-KOKX/NWS-", "ZCZC-WXR-TOR-036047+0030-3591420-KOKX/NWS-" }; strcpy(m.aj.condado, "036047");
	  for (int i = 0; i < 2; i++) { same_msg_t q; if (!same_parse(h[i], &q)) printf("SAME\n"); memmove(&m.same[1], &m.same[0], sizeof m.same[0] * 3); m.same[0] = (same_oida_t){ q, m.aprs.s, 1 }; m.v.n_same++; corre(70); }
	  mando_funcion(&m, FN_SAME); foto("same"); teclea("!B"); }
	/* satélites: los datos son del 5 de diciembre */
	printf("lista %d\n", satelites_guarda(&nf, tle, demo_satelites(tle)));
	mando_funcion(&m, FN_SAT); for (int i = 0; i < 9000; i++) mando_tic(&m, 5, 0, 0); foto("satelites");
	{ uint8_t ix[MAXSATS]; pasos_orden(ix, pasos_jd()); const pass_t *p = &passes[ix[0]]; const double f = (p->max_jd - pasos_jd()) * 86400 - 60; teclea("O"); for (int i = 0; i < 40; i++) mando_tic(&m, 5, 0, 0); foto("satelite_espera"); teclea("##"); foto("satelite_apunta_espera"); teclea("**"); if (f > 0) corre((int)f); for (int i = 0; i < 40; i++) mando_tic(&m, 5, 0, 0); }
	foto("satelite_paso"); teclea("#"); foto("satelite_cielo"); teclea("#"); foto("satelite_apunta"); teclea("!B");
	/* VOR */
	vfo_poner(&m.vfo, 113000000u); corre(2); foto("vor_nada");
	vor_de_mentira(216.7); ident_de_mentira("JRZ"); corre(1); foto("vor_sin_datos");
	{ static uint8_t b[61440]; FILE *q = fopen("datos/vor.dat", "rb"); const uint32_t n = q ? (uint32_t)fread(b, 1, sizeof b, q) : 0; if (q) fclose(q); memset(b + n, 0xFF, sizeof b - n); int bien = 1; for (int i = 1; i <= 15; i++) for (int k = 0; k < 4; k++) bien &= faros_parte(&nf, i % 15, k, b + 4096 * (i % 15) + 1024 * k); printf("VOR %d\n", bien); m.vor_leido = 0; }
	vor_de_mentira(216.7); ident_de_mentira("JRZ"); corre(1); foto("vor"); ident_de_mentira("TEST"); corre(1); foto("vor_test");
	vfo_poner(&m.vfo, 111300000u); corre(2); ident_de_mentira("IJR"); corre(1); foto("vor_ils");
	m = antes; m.aviso_ms = 0; m.v.aviso[0] = 0;
}

int main(int argc, char **argv)
{
	dir = argc > 1 ? argv[1] : ".";
	static uint8_t tx[256];
	memset(nor_, 0xFF, sizeof nor_); simbolos_carga();
	mando_inicio(&m, 0, mem_demo, 3, 7);
	m.v.dbm = -79; m.v.abierto = 1; m.v.bateria = 82;
	m.aj.huso = 1;
	foto("operacion_sin_gps");
	/* el indicativo, con el teclado: F, SETUP de APRS, Callsign */
	teclea("O0dddddO"); foto("ajuste_indicativo");
	teclea("33 2 *#777755577#");
	editor_inicio(&m.ed, 6, "EA7JRS");      /* lo mismo, ya escrito */
	teclea("O!B");
	teclea("O5"); teclea("dddB");           /* baliza por turnos */
	int k = 0;
	for (int i = 0; i < 600; i++) {
		alto_demo = 60 + 45 * sin(i / 95.0) + 12 * sin(i / 23.0);
		segundo(14, 22 + i / 60, i % 60, 36.5297 + i * 0.00003, -6.2924 + i * 0.00005, 12.4, 52.0);
		snprintf((char *)tx, 1, "%s", "");
		mando_tic(&m, 1000, tx, sizeof tx);
		const int t = i - 330;
		while (k < (int)(sizeof aire / sizeof *aire) && aire[k].t <= t) oye(aire[k++].f);
	}
	vfo_mr(&m.vfo); m.vfo.l[0].mem = 2; m.vfo.l[0].c = mem_demo[2].c;
	r.valida = 0; printf("pantalla entera %u bytes\n", (unsigned)pinta()); guardar(dir, "operacion");
	segundo(14, 32, 1, 36.5477, -6.2624, 12.4, 52.0); printf("un segundo más: %u bytes\n", (unsigned)pinta());
	m.v.dbm = -90; printf("solo cambia la señal: %u bytes\n", (unsigned)pinta()); printf("nada cambia: %u bytes\n", (unsigned)pinta());
	teclea("B7#1O"); foto("operacion_b_hf");
	teclea("B433"); foto("operacion_tecleo"); teclea("B");
	teclea("O"); foto("menu_f_aprs"); teclea("d"); foto("menu_f_radio"); teclea("d"); foto("menu_f_nav"); teclea("d"); foto("menu_f_sistema");
	teclea("!3"); foto("menu_f_asignar"); teclea("4 B");
	teclea("!O"); foto("ajustes");
	teclea("ddO"); foto("ajustes_aprs"); teclea("dddOd"); foto("ajustes_cambiar"); teclea("BB");
	teclea("dddddd"); foto("ajustes_abajo"); teclea("uuuuuO"); foto("ajustes_audio"); teclea("ddOd"); foto("ajustes_reduccion"); teclea("BB");
	teclea("dO"); foto("ajustes_cw"); teclea("dddddd"); foto("ajustes_cw_2"); teclea("BddO"); foto("ajustes_ecualizador"); teclea("OuuO"); teclea("B"); teclea("dO"); foto("ajustes_fm"); teclea("BddO"); foto("ajustes_radio"); teclea("BdO"); foto("ajustes_ssb"); teclea("B"); teclea("uuuuuuuuuu");
	teclea("8436"); foto("ajustes_buscar"); teclea("Odd"); foto("ajustes_tema_noche"); teclea("B!B");
	teclea("!3#"); teclea("d"); foto("estaciones"); teclea("OO"); foto("brujula");
	teclea("#"); foto("gps"); teclea("#"); foto("altitud"); teclea("#"); foto("reloj"); teclea("!B");
	teclea("!3OO"); teclea("!BO6"); teclea("!B");
	teclea("!2"); foto("mensajes");
	teclea("dO "); teclea("O855 666 999 0333 33 0222 2 6 444 66 666 1B "); 
	teclea("O888 666 999 03 33 0222 2 6 444 66 666 "); foto("escribir"); teclea("O "); foto("conversacion"); teclea("#O"); foto("rapidos"); teclea("3uuuO"); foto("mensaje_guardado"); teclea("!B");
	teclea("O5"); foto("baliza"); teclea("!B");
	m.aj.programa[3] = FN_MAP;
	teclea("O4"); foto("mapa"); teclea("**"); foto("mapa_cerca"); teclea("##"); teclea("!B");
	m.aj.rumbo_arriba = m.v.rumbo_arriba = 1; teclea("O4d"); foto("mapa_rumbo"); teclea("!B"); m.aj.rumbo_arriba = m.v.rumbo_arriba = 0;
	{ const mando_t antes = m;             /* hombre al agua, y dos minutos después */
	teclea("!a ");
	for (int i = 0; i < 130; i++) { segundo(14, 32 + (i + 2) / 60, (i + 2) % 60, 36.5477 + i * 0.00002, -6.2624 + i * 0.00004, 6.2, 58.0); mando_tic(&m, 1000, 0, 0); }
	foto("mob"); teclea("!BO4"); foto("mob_mapa"); teclea("!a"); foto("mob_acabar");
	m = antes; m.aviso_ms = 0; }
	teclea("!**"); foto("bloqueo"); teclea("!* ");
	teclea("!OuuOdO"); foto("ajustes_fabrica"); teclea("BuO"); foto("acerca"); teclea("!B");
	{ const mando_t antes = m;             /* DIAG, con una portadora de AM en banda aérea */
	vfo_poner(&m.vfo, 125000000u); mando_funcion(&m, FN_DIAG); mando_tic(&m, 100, 0, 0);
	m.v.diag = (diag_t){ .hay = 1, .rec = 1, .ruido = 17, .glitch = 0, .snr = 22, .sql = 4, .ganancia = -34, .dbm = -67, .pila_dv = 82, .reloj120 = 1, .guarda = 1, .gps = 1, .arranque = ARR_ENCENDIDA, .hick = 1, .hick_ppm = 420, .libre = 5064, .s = 754 };
	m.v.abierto = 1; foto("diag");
	vfo_poner(&m.vfo, 145500000u); mando_tic(&m, 100, 0, 0); m.v.diag.ganancia = 0; m.v.diag.dbm = -118; m.v.diag.ruido = 38; m.v.diag.glitch = 1; m.v.diag.snr = 9; m.v.diag.vacio = -122;
	m.v.diag.hay_sinad = 1; m.v.diag.sinad10 = 123; m.v.diag.psof10 = 151; foto("diag_sinad"); m = antes; }
	{ mando_t antes = m;        /* banda aérea, canal de 8,33 kHz: el número arriba y la frecuencia abajo */
	vfo_poner(&m.vfo, 132010000u); vfo_paso_poner(vfo_ahora(&m.vfo), 8330u); mando_tic(&m, 100, 0, 0); foto("operacion_833"); m = antes; }
	{ mando_t antes = m;        /* ACARS, con mensajes inventados */
	static const struct { const char *r, *v, *e, *q; char b; } ej[4] = { { "EC-MLP", "IB3952", "H1", "#M1BPOSN3631W00617,VJF,104215,350,ROTAX,1051,SVL,M54,27045,142", '3' }, { "EC-NBE", "", "_d", "", 'S' }, { "EC-NBE", "VY1274", "QC", "LEJR1038 LEBL 0042", '1' }, { "G-EUUY", "BA0492", "5Z", "REQ GATE INFO LEMG", '7' } };
	mando_funcion(&m, FN_ACARS);
	for (int i = 0; i < 4; i++) { acars_t *a = &m.acars[i].m; snprintf(a->matricula, 8, "%s", ej[i].r); snprintf(a->vuelo, 7, "%s", ej[i].v); snprintf(a->etiqueta, 3, "%s", ej[i].e); snprintf(a->texto, sizeof a->texto, "%s", ej[i].q); a->n = (uint8_t)strlen(a->texto); a->de_tierra = ej[i].b == 'S'; m.acars[i].s = m.aprs.s > 40u * (unsigned)i ? m.aprs.s - 40u * (unsigned)i : 0; }
	m.v.n_acars = 4; foto("acars"); memset(m.acars, 0, sizeof m.acars); m.v.n_acars = 0; m = antes; }
	{ mando_t antes = m;        /* AllStarLink: enlazar con un nodo; los últimos, abajo */
	mando_funcion(&m, FN_ASL); asl_recent_add(m.asl_mem, 2000); asl_recent_add(m.asl_mem, 27339); asl_recent_add(m.asl_mem, 51018);
	m.v.asl.nodo = 51018; foto("allstar"); m = antes; }
	socorro();
	radio_fm(); modems(); telegrafia();
	m.v.dbm = -48; m.aj.tema = m.v.tema = TEMA_CLARO; foto("operacion_claro"); m.v.tema = TEMA_NOCHE; foto("operacion_noche");
	teclea("!3"); foto("estaciones_noche"); m.v.tema = TEMA_OSCURO;
	const char *f[] = { "EA7ZZA-9", "EA7ZZC-13" }, *n[] = { "ficha_movil", "ficha_meteo" };
	for (int i = 0; i < 2; i++) { m.v.cual = P_FICHA; strcpy(m.v.con, f[i]); m.v.boton = (uint8_t)i; foto(n[i]); }
	gps_tick(120000); m.v.cual = P_RELOJ; foto("reloj_sin_gps");
	m.v.cual = P_DSC; m.v.oir_canal = 0; m.v.dsc_banda = 1; foto("dsc_onda_corta"); m.v.dsc_banda = 0;   /* DSC en 2187,5 kHz */
	return 0;
}

uint32_t board_ticks(void) { return 0; }
