/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "sonido.h"
#include <string.h>
#include "adsp.h"

void sonido_de(const ajustes_t *a, modo_t m, uint32_t hz, sonido_t *s)
{
	/* del orden del menú (de menos a más) al número que entiende cada pieza */
	static const uint8_t cw_a[3] = { 1, 0, 2 }, cw_n[3] = { 1, 0, 2 };              /* adsp_cw: 0 es 225 Hz y 700 Hz */
	static const uint8_t am[7] = { 4, 5, 3, 6, 2, 1, 0 };                           /* 0x3102: 0 = 6 kHz, 1 = 4, 2 = 3, 3 = 2, 4 = 1, 5 = 1,8, 6 = 2,5 */
	static const uint8_t ssb[6] = { 4, 5, 0, 1, 2, 3 };                             /* 0 = 1,2 kHz, 1 = 2,2, 2 = 3, 3 = 4, 4 = 0,5, 5 = 1 */
	static const uint8_t dsp[3][2] = { { ADSP_CLEAN, ADSP_NOTCH }, { ADSP_NR, ADSP_BOTH }, { ADSP_NR2, ADSP_BOTH2 } };
	memset(s, 0, sizeof *s);
	s->si_am = am[a->son.am_oc % 7]; s->si_ssb = ssb[a->son.ssb % 6];
	s->cw_ancho = cw_a[a->son.cw_ancho % 3]; s->cw_tono = cw_n[a->son.cw_tono % 3];
	if (m == M_APRS && hz < 28000000u) s->si_ssb = 1;       /* APRS a 300 bd: 2,2 kHz, que los tonos de 1600 y 1800 Hz no caben en los filtros estrechos */
	if (m == M_APRS || m == M_WFM) return;          /* los datos van al decodificador sin tocar; la radio comercial no pasa por el procesador */
	s->altavoz = 1;
	s->adsp = dsp[a->son.nr % 3][a->son.notch & 1];
	s->blanker = a->son.blanker & 1;
	s->graves = (int8_t)(a->son.graves * 3); s->agudos = (int8_t)(a->son.agudos * 3);
	switch (m) {
	case M_CW: s->banda = 1; s->agc = a->son.agc & 1; break;
	case M_LSB: case M_USB: s->banda = 2; s->agc = a->son.agc & 1; break;
	case M_AM: s->banda = (uint8_t)(a->son.am_aire && hz >= 117975000u && hz < 137000000u ? 4 : 3); s->agc = a->son.agc & 1; break;
	default: break;                                 /* FM: el control de nivel lo hace el propio demodulador */
	}
}
