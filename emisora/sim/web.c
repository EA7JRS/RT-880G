/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La emisora en el navegador: el mismo código, compilado a WebAssembly. La página hace de GPS, de teclado y de aire. */
#include <stddef.h>
#include <string.h>
#include "ax25.h"
#include "gps.h"
#include "mando.h"
#include "memoria.h"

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
	ajustes_t a;
	return guarda_lee(&nf, &gu_ajustes, &a, (int)sizeof a);
}
WEB(pantalla_) void *pantalla_(void) { return fb; }
WEB(buffer) char *buffer(void) { return texto_; }
WEB(pinta) uint32_t pinta(void) { return refrescar(&r, pantalla, &m.v, enviar, 0); }
WEB(tic) int tic(uint32_t apretadas, uint32_t ms)       /* >0: hay una trama en buffer, en texto */
{
	const pulsa_t p = teclas_lee(&t, apretadas, ms);
	if (p.gesto) mando_tecla(&m, p);
	gps_tick(ms);
	const int n = mando_tic(&m, ms, f, (int)sizeof f);
	guardado |= memoria_tic(&me, &m, &nf, ms, !n);
	if (!n) return 0;
	aprs_salio(&m.aprs);
	return ax25_to_tnc2(f, n, texto_, (int)sizeof texto_);
}
WEB(ptt) void ptt(void) { mando_ptt(&m); }
WEB(nmea) void nmea(void) { for (const char *p = texto_; *p; p++) gps_byte(*p); }
WEB(oye) int oye(void) { const int n = ax25_from_tnc2(texto_, f, (int)sizeof f); return n ? mando_oida(&m, f, n) : -1; }
WEB(ajusta) void ajusta(int dbm, int bateria, int abierta) { m.v.dbm = dbm; m.v.bateria = (uint8_t)bateria; m.v.tx_abierta = (uint8_t)abierta; }
WEB(yo) const char *yo(void) { return m.aprs.yo; }
WEB(hz) uint32_t hz(void) { return vfo_ahora(&m.vfo)->hz; }
WEB(huso) void huso(int h) { m.aj.huso = (int8_t)h; ajustes_sella(&m.aj); m.v.huso = (int8_t)h; }
