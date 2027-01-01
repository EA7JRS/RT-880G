/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "sonido.h"
#include "canal_aire.h"
#include <string.h>
#include "adsp.h"

uint16_t sonido_nota_hz(int i) { return (uint16_t)(300 + 50 * (i >= 0 && i <= 14 ? i : 8)); }

void sonido_de(const ajustes_t *a, modo_t m, uint32_t hz, sonido_t *s)
{
	/* del orden del menú (de menos a más) al número que entiende cada pieza */
	/* adsp_cw() de WAVE-X+ 2.1.25: anchos 0 = 250, 1 = 50, 2 = 100, 3 = 150, 4 = 350, 5 = 500 Hz; notas 0 = 700, 1..8 = 300..650, 9..14 = 750..1000 Hz */
	static const uint8_t cw_a[6] = { 1, 2, 3, 0, 4, 5 };                            /* menú: 50, 100, 150, 250, 350, 500 Hz */
	const uint16_t nota = sonido_nota_hz(a->son.cw_tono);
	static const uint8_t am[7] = { 4, 5, 3, 6, 2, 1, 0 };                           /* 0x3102: 0 = 6 kHz, 1 = 4, 2 = 3, 3 = 2, 4 = 1, 5 = 1,8, 6 = 2,5 */
	static const uint8_t ssb[6] = { 4, 5, 0, 1, 2, 3 };                             /* 0 = 1,2 kHz, 1 = 2,2, 2 = 3, 3 = 4, 4 = 0,5, 5 = 1 */
	static const uint8_t dsp[3][2] = { { ADSP_CLEAN, ADSP_NOTCH }, { ADSP_NR, ADSP_BOTH }, { ADSP_NR2, ADSP_BOTH2 } };
	memset(s, 0, sizeof *s);
	s->si_am = am[a->son.am_oc % 7]; s->si_ssb = ssb[a->son.ssb % 6];
	s->cw_ancho = cw_a[a->son.cw_ancho % 6];
	s->cw_tono = (uint8_t)(nota == 700 ? 0 : nota < 700 ? (nota - 300) / 50 + 1 : (nota - 750) / 50 + 9);
	s->cw_nota = nota; s->cw_desp = (int16_t)(a->son.cw_desp * 50);
	if (m == M_APRS && hz < 28000000u) s->si_ssb = 1;       /* APRS a 300 bd: 2,2 kHz, que los tonos de 1600 y 1800 Hz no caben en los filtros estrechos */
	if (m == M_APRS || m == M_WFM) return;          /* los datos van al decodificador sin tocar; la radio comercial no pasa por el procesador */
	s->altavoz = 1;
	s->adsp = dsp[a->son.nr % 3][a->son.notch & 1];
	s->blanker = a->son.blanker & 1;
	s->graves = (int8_t)(a->son.graves * 3); s->agudos = (int8_t)(a->son.agudos * 3);
	switch (m) {
	case M_CW: s->banda = 1; s->agc = a->son.agc & 1; break;
	case M_LSB: case M_USB: s->banda = 2; s->agc = a->son.agc & 1; break;
	case M_AM: s->banda = (uint8_t)((a->son.am_aire == 1 && hz >= 117975000u && hz < 137000000u) || (a->son.am_aire != 2 && aire_833(hz)) ? 4 : 3); s->agc = a->son.agc & 1; break;
	default: break;                                 /* FM: el control de nivel lo hace el propio demodulador */
	}
}
