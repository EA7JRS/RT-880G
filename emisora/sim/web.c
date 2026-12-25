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

#define WEB(n) __attribute__((export_name(#n)))
static mando_t m;
static teclas_t t;
static refresco_t r;
static uint32_t fb[ALTO][ANCHO];
static char texto_[400];
static uint8_t f[AX25_MAX];
static const memoria_t mem[] = {
	{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u } },
	{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u } },
	{ "DEMO RPT", { 145775000u, -600000, 885, M_FM, 0, 12500u } },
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
static int n_lee(uint32_t d, void *b, uint32_t n) { memcpy(b, nor + d - GU_BASE, n); return 1; }
static int n_escribe(uint32_t d, const void *b, uint32_t n) { for (uint32_t i = 0; i < n; i++) nor[d - GU_BASE + i] &= ((const uint8_t *)b)[i]; return 1; }
static int n_borra(uint32_t d) { memset(nor + d - GU_BASE, 0xFF, GU_SECTOR); return 1; }
static const flash_t nf = { n_lee, n_escribe, n_borra };
WEB(flash) void *flash(void) { return nor; }
WEB(cambio) int cambio(void) { const int g = guardado; guardado = 0; return g; }
WEB(inicio) int inicio(uint32_t semilla)        /* 1 si había ajustes guardados */
{
	memoria_arranca(&me, &m, &nf, mem, 3, semilla);
	teclas_inicio(&t); r.valida = 0; m.v.bateria = 82; m.v.dbm = -118;
	satelites_inicio(&nf);
	if (!nsats) { static uint8_t b[16 + 176 * 8]; satelites_guarda(&nf, b, demo_satelites(b)); }
	dsc_start(); ndsc = nb406 = 0;
	ajustes_t a;
	return guarda_lee(&nf, &gu_ajustes, &a, (int)sizeof a);
}
WEB(pantalla_) void *pantalla_(void) { return fb; }
WEB(buffer) char *buffer(void) { return texto_; }
WEB(pinta) uint32_t pinta(void) { return refrescar(&r, pantalla, &m.v, enviar, 0); }
/* Con la pantalla de VOR abierta, una emisora de mentira en el radial que toca más un grado y medio */
static void emisora_vor(uint32_t ms)
{
	static uint32_t k, t8, seg;
	static int16_t x[480];
	if (mando_sintonia(&m).dec != DEC_VOR) return;
	uint8_t ix[8]; int32_t la, lo;
	if (!gps_best(&la, &lo)) return;
	const int q = vor_cerca(la, lo, ix, 8), i = donde_vor(&m.v, ix, q);
	const double rad = (vor_radial_gps(&vor_lista[ix[i]], la, lo, 2026.98) + 15 + m.aj.vor_aj) * M_PI_D / 1800;
	for (uint32_t n = 0; n < ms * 24u; n++, k = (k + 1) % 24000u) {
		const double w = 2 * M_PI_D * 30 * k / 24000;
		x[n % 480] = (int16_t)(2400 * (m_cos(w - rad) + m_cos(2 * M_PI_D * (9960. * k / 24000 - (uint32_t)(9960. * k / 24000)) + 16 * m_sin(w))));
		if (n % 480 == 479 || n == ms * 24u - 1) vor_muestras(x, (int)(n % 480) + 1, 0);
	}
	for (uint32_t n = 0; n < ms * 8u; n++, t8 = (t8 + 1) % 80000u) {
		seg = seg * 1664525u + 1013904223u;
		x[n % 480] = (int16_t)((demo_ident(vor_lista[ix[i]].id, t8 / 8) ? 1200 * m_sin(2 * M_PI_D * (t8 % 400) * 51 / 400) : 0) + (int32_t)(seg >> 22) - 512);
		if (n % 480 == 479 || n == ms * 8u - 1) vorid_muestras(x, (int)(n % 480) + 1);
	}
}
WEB(mar) void mar(int n) { if (n < 3) demo_dsc_cual(n); else demo_406(n - 3); if (n == 1 && !m.aj.mmsi[0][0]) { strcpy(m.aj.mmsi[0], "224000099"); ajustes_sella(&m.aj); m.guardar = 1; } }
WEB(tono) int tono(void) { return mando_tono(&m); }
WEB(tic) int tic(uint32_t apretadas, uint32_t ms)       /* >0: hay una trama en buffer, en texto */
{
	const pulsa_t p = teclas_lee(&t, apretadas, ms);
	if (p.gesto) mando_tecla(&m, p);
	gps_tick(ms);
	emisora_vor(ms);
	const int n = mando_tic(&m, ms, f, (int)sizeof f);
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
WEB(huso) void huso(int h) { m.aj.huso = (int8_t)h; ajustes_sella(&m.aj); m.v.huso = (int8_t)h; }

uint32_t board_ticks(void) { return 0; }
