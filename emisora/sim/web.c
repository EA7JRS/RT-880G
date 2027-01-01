/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La emisora en el navegador: el mismo código, compilado a WebAssembly. La página hace de GPS, de teclado y de aire. */
#include <stddef.h>
#include <string.h>
#include "ax25.h"
#include "gps.h"
#include "mando.h"
#include "memoria.h"
#include "fmath.h"
#include "mar.h"
#include "aire.h"
#include "vor_dat.h"
#include "simb_dat.h"
#include "simb.h"

#define WEB(n) __attribute__((export_name(#n)))
static mando_t m;
static teclas_t t;
static refresco_t r;
static uint32_t fb[ALTO][ANCHO];
static char texto_[400];
static uint8_t f[AX25_MAX];
static const memoria_t mem[] = {
	{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } },
	{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u, 0 } },
	{ "DEMO RPT", { 145775000u, -600000, 885, M_FM, 0, 12500u, 0 } },
};
static void enviar(int x, int y, int w, int h, const color_t *p, int salto, void *c)
{
	(void)c;
	for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
		const uint32_t k = p[j * salto + i], a = (k >> 11) * 255 / 31, g = (k >> 5 & 63) * 255 / 63, b = (k & 31) * 255 / 31;
		fb[y + j][x + i] = 0xFF000000u | b << 16 | g << 8 | a;
	}
}
/* La flash: la página la guarda en el navegador */
static uint8_t nor[GU_FIN - GU_BASE];
static int guardado;
static memoria_estado_t me;
/* los VOR y los símbolos van dentro de la página, donde estarían en la radio */
static int n_lee(uint32_t d, void *b, uint32_t n)
{
	if (d >= GU_SIMB && d < GU_BASE) { const uint32_t k = d - GU_SIMB; if (k + n > sizeof simb_dat) return 0; memcpy(b, simb_dat + k, n); return 1; }
	if (d < GU_BASE) { const uint32_t k = d - GU_DATOS - GU_SECTOR; if (k + n > sizeof vor_dat) return 0; memcpy(b, vor_dat + k, n); return 1; }
	memcpy(b, nor + d - GU_BASE, n); return 1;
}
static int n_escribe(uint32_t d, const void *b, uint32_t n) { for (uint32_t i = 0; i < n; i++) nor[d - GU_BASE + i] &= ((const uint8_t *)b)[i]; return 1; }
static int n_borra(uint32_t d) { memset(nor + d - GU_BASE, 0xFF, GU_SECTOR); return 1; }
static const flash_t nf = { n_lee, n_escribe, n_borra };
WEB(flash) void *flash(void) { return nor; }
WEB(cambio) int cambio(void) { const int g = guardado; guardado = 0; return g; }
WEB(inicio) int inicio(uint32_t semilla)        /* 1 si había ajustes guardados */
{
	memoria_arranca(&me, &m, &nf, mem, 3, semilla);
	teclas_inicio(&t); r.valida = 0; m.v.bateria = 82; m.v.dbm = -118;
	satelites_inicio(&nf); faros_inicio(&nf); simb_inicio(&nf);
	if (!nsats) { static uint8_t b[16 + 176 * 8]; satelites_guarda(&nf, b, demo_satelites(b)); }
	dsc_start(); ndsc = nb406 = 0;
	ajustes_t a;
	return guarda_lee(&nf, &gu_ajustes, &a, (int)sizeof a);
}
WEB(pantalla_) void *pantalla_(void) { return fb; }
WEB(buffer) char *buffer(void) { return texto_; }
WEB(pinta) uint32_t pinta(void) { return refrescar(&r, pantalla, &m.v, enviar, 0); }
/* Entre 108 y 117,975 MHz, una emisora de mentira: JRZ en el radial 216,7; en 111,30 solo la identificación de un ILS */
static void emisora_vor(uint32_t ms)
{
	static uint32_t k, t8, seg;
	static int16_t x[480];
	const sintonia_t q = mando_sintonia(&m);
	if (q.dec != DEC_VOR || (q.hz != 113000000u && q.hz != 111300000u)) return;
	const int ils = q.hz == 111300000u;
	const double rad = (2167 + m.aj.vor_aj) * M_PI_D / 1800;
	if (!ils) for (uint32_t n = 0; n < ms * 24u; n++, k = (k + 1) % 24000u) {
		const double w = 2 * M_PI_D * 30 * k / 24000;
		x[n % 480] = (int16_t)(2400 * (m_cos(w - rad) + m_cos(2 * M_PI_D * (9960. * k / 24000 - (uint32_t)(9960. * k / 24000)) + 16 * m_sin(w))));
		if (n % 480 == 479 || n == ms * 24u - 1) vor_muestras(x, (int)(n % 480) + 1, 0);
	}
	for (uint32_t n = 0; n < ms * 8u; n++, t8 = (t8 + 1) % 80000u) {
		seg = seg * 1664525u + 1013904223u;
		x[n % 480] = (int16_t)((demo_ident(ils ? "IJR" : "JRZ", t8 / 8) ? 1200 * m_sin(2 * M_PI_D * (t8 % 400) * 51 / 400) : 0) + (int32_t)(seg >> 22) - 512);
		if (n % 480 == 479 || n == ms * 8u - 1) vorid_muestras(x, (int)(n % 480) + 1);
	}
}
/* APRS por el módem del procesador: en 10,1476 MHz, un velero a 300 bd; en 432,500 MHz, dos trackers en FSK 4800; en
 * 144,800 MHz, dos estaciones lejanas en AFSK 1200, con ruido (6 dB), que es para lo que está el demodulador de señal
 * débil. El audio pasa de verdad por el decodificador, al ritmo del reloj */
static void emisora_aprs(uint32_t ms)
{
	static const char *const t300[] = { "EA7ZZH-8>APLJRT:!3615.20N/00702.60WY245/005Velero en travesia", "CT1ZZK-8>APLJRT:!3655.40N/00830.10WY080/006Rumbo a Cadiz" };
	static const char *const t12[] = { "EA7ZZN-9>APLJRT,WIDE1-1:!3712.40N/00545.10W>270/085Lejos, con ruido", "EA7ZZP-7>APLJRT,WIDE1-1,WIDE2-1:!3648.20N/00533.70W[/A=002100En la sierra" };
	static const char *const t48[] = { "EA7ZZJ-7>APLJRT:!3631.80N/00617.00W[/A=000030Tracker por FSK", "EA7ZZL-9>APLJRT:!3638.50N/00610.20W>090/040Tracker LoRa+" };
	static int16_t x[26000];
	static int n, i;
	static uint32_t espera = 3000, cual;
	static uint8_t antes;
	const sintonia_t q = mando_sintonia(&m);
	const int es300 = q.dec == DEC_APRS300 && q.hz == 10147600u, es96 = q.dec == DEC_APRS96 && q.hz == 432500000u, es48 = (q.dec == DEC_APRS48 || es96) && q.hz == 432500000u;      /* a 9600, las mismas muestras al doble de ritmo */
	if (q.dec != antes) { antes = q.dec; n = i = 0; espera = 3000; }
	const int es12 = q.dec == DEC_APRS12 && q.hz == 144800000u;
	if (!es300 && !es48 && !es12) return;
	if (!n) {
		if (espera > ms) { espera -= ms; return; }
		const int k = ax25_from_tnc2(es12 ? t12[cual % 2] : es300 ? t300[cual % 2] : t48[cual % 2], f, (int)sizeof f);
		n = es12 ? aire_1200(f, k, FEC_AX25, cual & 2 ? 8 : 16, cual & 2 ? 700 : 1400, cual + 1, x, 26000) : es300 ? aire_300(f, k, x, 26000) : aire_4800(f, k, FEC_AX25, x, 26000); i = 0; cual++;
		if (!n) return;
	}
	int van = (int)(ms * (es12 ? 12u : es300 ? 8u : es96 ? 48u : 24u));
	if (van > n - i) van = n - i;
	for (int k = 0; k < van; k += 240) modem_audio((dec_t)q.dec, x + i + k, van - k < 240 ? van - k : 240);
	if ((i += van) >= n) { n = 0; espera = 12000; }
}
WEB(mar) void mar(int n) { if (n < 3) demo_dsc_cual(n); else demo_406(n - 3); if (n == 1 && !m.aj.mmsi[0][0]) { strcpy(m.aj.mmsi[0], "224000099"); ajustes_sella(&m.aj); m.guardar = 1; } }
WEB(tono) int tono(void) { return mando_tono(&m); }
WEB(luz) int luz(void) { return mando_luz(&m); }             /* 0: la pantalla apagada por Backlight */
/* Telegrafía: el manipulador, de milisegundo en milisegundo, y lo que ha salido en puntos y rayas, para «En el aire» */
static char cw_txt[48];
static uint8_t cw_n, cw_fin_;
static void manipula(uint32_t apretadas, uint32_t ms)
{
	static uint16_t dura, hueco;
	static uint8_t antes;
	const uint32_t punto = 1200u / (m.aj.cw.wpm >= CW_WPM_MIN ? m.aj.cw.wpm : 20u);
	while (ms--) {
		const cw_estado_t e = mando_manipula(&m, 1, apretadas >> T_LAT1 & 1, apretadas >> T_LAT2 & 1);
		if (e == CW_ABAJO) { if (antes != CW_ABAJO) { if (hueco >= 2 * punto && cw_n && cw_n < sizeof cw_txt - 2) cw_txt[cw_n++] = ' '; dura = 0; } dura++; hueco = 0; }
		else if (antes == CW_ABAJO && cw_n < sizeof cw_txt - 2) cw_txt[cw_n++] = dura >= 2 * punto ? '-' : '.';
		if (e == CW_ARRIBA && hueco < 60000) hueco++;
		if (e == CW_RX && antes != CW_RX) { cw_txt[cw_n] = 0; cw_n = 0; cw_fin_ = 1; hueco = 0; }
		antes = (uint8_t)e;
	}
}
WEB(cw_fin) int cw_fin(void) { const int f = cw_fin_; cw_fin_ = 0; return f; }      /* 1: ha acabado una transmisión; está en cw_texto() */
WEB(cw_texto) const char *cw_texto(void) { return cw_txt; }
WEB(cw_tx) int cw_tx(void) { return m.cw.tx; }
WEB(tic) int tic(uint32_t apretadas, uint32_t ms)       /* >0: hay una trama en buffer, en texto */
{
	const pulsa_t p = teclas_lee(&t, apretadas, ms);
	if (p.gesto) mando_tecla(&m, p);
	manipula(apretadas, ms);
	gps_tick(ms);
	emisora_vor(ms);
	emisora_aprs(ms);
	const int n = mando_tic(&m, ms, f, (int)sizeof f);
	{ static uint32_t g, ms_; const sintonia_t q = mando_sintonia(&m);      /* radio comercial: en 98,0 MHz, una emisora inventada; unos 11 grupos por segundo */
	  if (q.modo == M_WFM && q.hz == 98000000u) for (ms_ += ms; ms_ >= 88; ms_ -= 88) demo_rds(g++, 0); }
	{ const sintonia_t q = mando_sintonia(&m); static uint32_t espera; if (!q.busca) espera = 0; else if ((espera += ms) > 600) { espera = 0; mando_emisora(&m, demo_busca(q.hz, q.busca)); } }       /* la búsqueda tarda un poco */
	for (int k = 0; k < 12; k++) {          /* SCOPE: doce puntos por tic; en la radio dependerá de lo que tarde en asentarse el nivel */
		const sintonia_t q = mando_sintonia(&m);
		if (!q.mide || mando_nivel(&m, q.hz, demo_espectro(q.hz, m.bar->pasadas))) break;
	}
	guardado |= memoria_tic(&me, &m, &nf, ms, !n);
	if (!n) return 0;
	aprs_salio(&m.aprs);
	return ax25_to_tnc2(f, n, texto_, (int)sizeof texto_);
}
WEB(ptt) void ptt(void) { mando_ptt(&m); }
WEB(nmea) void nmea(void) { for (const char *p = texto_; *p; p++) gps_byte(*p); }
WEB(oye) int oye(void) { const int n = ax25_from_tnc2(texto_, f, (int)sizeof f); return n ? mando_oida(&m, f, n) : -1; }
WEB(ajusta) void ajusta(int dbm, int bateria, int abierta) { mando_senal(&m, dbm, dbm > -105); m.v.bateria = (uint8_t)bateria; m.v.tx_abierta = (uint8_t)abierta; }
WEB(yo) const char *yo(void) { return m.aprs.yo; }
WEB(hz) uint32_t hz(void) { return vfo_ahora(&m.vfo)->hz; }
WEB(oidas) int oidas(void) { return m.aprs.est.n; }             /* estaciones en la lista (para las pruebas del simulador) */
WEB(sint) uint32_t sint(void) { const sintonia_t q = mando_sintonia(&m); return (uint32_t)q.dec << 8 | q.modo; }
WEB(huso) void huso(int h) { m.aj.huso = (int8_t)h; ajustes_sella(&m.aj); m.v.huso = (int8_t)h; }

uint32_t board_ticks(void) { return 0; }
