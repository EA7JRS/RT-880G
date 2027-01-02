/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "bandas.h"
#include "cb27.h"

#include "bandplan.h"
#include "region.h"

#define R1 1
#define R2 2
#define R3 4
#define T (R1 | R2 | R3)
/* Como son en la Región 1; lo que cambia en las otras va debajo. Por orden de frecuencia. */
static const banda_t bandas[] = {
	{ "LW",     153000u,    279000u,    198000u,    9000u,  M_AM, T },
	{ "MW",     520000u,    1710000u,   738000u,    9000u,  M_AM, T },
	{ "80 m",   3500000u,   3800000u,   3650000u,   1000u,  M_LSB, T },
	{ "49 m",   5900000u,   6200000u,   6000000u,   5000u,  M_AM, T },
	{ "40 m",   7000000u,   7200000u,   7100000u,   1000u,  M_LSB, T },
	{ "41 m",   7200000u,   7450000u,   7325000u,   5000u,  M_AM, T },
	{ "31 m",   9400000u,   9900000u,   9600000u,   5000u,  M_AM, T },
	{ "30 m",   10100000u,  10150000u,  10110000u,  1000u,  M_CW, T },
	{ "20 m",   14000000u,  14350000u,  14200000u,  1000u,  M_USB, T },
	{ "17 m",   18068000u,  18168000u,  18130000u,  1000u,  M_USB, T },
	{ "15 m",   21000000u,  21450000u,  21250000u,  1000u,  M_USB, T },
	{ "12 m",   24890000u,  24990000u,  24940000u,  1000u,  M_USB, T },
	{ "CB",     26960000u,  27410000u,  27065000u,  10000u, M_FM, T },
	{ "10 m",   28000000u,  29700000u,  29600000u,  10000u, M_FM, T },
	{ "6 m",    50000000u,  52000000u,  51510000u,  10000u, M_FM, T },
	{ "4 m",    70150000u,  70250000u,  70200000u,  12500u, M_FM, R1 },
	{ "FM",     87500000u,  107950000u, 98000000u,  100000u, M_WFM, T },
	{ "NAV",    108000000u, 117975000u, 113000000u, 50000u, M_AM, T },
	{ "AIR",    117975000u, 137000000u, 121500000u, 25000u, M_AM, T },
	{ "2 m",    144000000u, 146000000u, 145500000u, 12500u, M_FM, T },
	{ "MARINE", 156000000u, 162050000u, 156800000u, 25000u, M_FM, T },
	{ "1.25 m", 222000000u, 225000000u, 223500000u, 10000u, M_FM, R2 },
	{ "70 cm",  430000000u, 440000000u, 433500000u, 12500u, M_FM, T },
	{ "PMR",    446000000u, 446200000u, 446006250u, 12500u, M_FM, R1 },
};
const int n_bandas = sizeof bandas / sizeof bandas[0];
enum { B_MW = 1, B_80 = 2, B_40 = 4, B_6 = 14, B_2 = 19, B_70 = 22 };          /* sus sitios en bandas[]: cambian si se mete una antes */
/* Las mismas bandas en las otras regiones (planes de la IARU: R2, MF/HF de 2008 y VHF de 2016; R3-004 rev. 2, 2019) */
static const struct { uint8_t cual; banda_t b; } otra[] = {
	{ B_MW, { "MW",    530000u,    1700000u,   1000000u,   10000u, M_AM, R2 } },       /* canales de 10 kHz */
	{ B_80, { "80 m",  3500000u,   4000000u,   3850000u,   1000u,  M_LSB, R2 } },
	{ B_80, { "80 m",  3500000u,   3900000u,   3650000u,   1000u,  M_LSB, R3 } },
	{ B_40, { "40 m",  7000000u,   7300000u,   7150000u,   1000u,  M_LSB, R2 } },
	{ B_6,  { "6 m",   50000000u,  54000000u,  52525000u,  10000u, M_FM, R2 | R3 } },
	{ B_2,  { "2 m",   144000000u, 148000000u, 146520000u, 10000u, M_FM, R2 } },
	{ B_2,  { "2 m",   144000000u, 148000000u, 145500000u, 12500u, M_FM, R3 } },
	{ B_70, { "70 cm", 420000000u, 450000000u, 446000000u, 12500u, M_FM, R2 } },
};
_Static_assert(B_70 < sizeof bandas / sizeof bandas[0], "las bandas con variantes, por su sitio");

static uint8_t region = 1;
void bandas_region(int r) { region = (uint8_t)(r >= 1 && r <= 3 ? r : 1); }
int bandas_region_ahora(void) { return region; }
static int aqui(uint8_t donde) { return donde >> (region - 1) & 1; }
const banda_t *banda(int i)
{
	static const banda_t nada = { "", 0, 0, 0, 0, M_FM, 0 };
	if (i < 0 || i >= n_bandas) return &nada;
	for (unsigned k = 0; k < sizeof otra / sizeof otra[0]; k++) if (otra[k].cual == i && aqui(otra[k].b.donde)) return &otra[k].b;
	return aqui(bandas[i].donde) ? &bandas[i] : &nada;
}
int banda_de(uint32_t hz)
{
	for (int i = 0; i < n_bandas; i++) { const banda_t *b = banda(i); if (b->a && hz >= b->de && hz <= b->a) return i; }
	return -1;
}

receptor_t receptor_de(uint32_t hz, modo_t m)
{
	const int bk = (hz >= 18000000u && hz <= 620000000u) || (hz >= 840000000u && hz <= 1000000000u);
	const int si_am = (hz >= 153000u && hz <= 279000u) || (hz >= 520000u && hz <= 1710000u) || (hz >= 2300000u && hz <= 30000000u);
	switch (m) {
	case M_FM: return bk ? RX_BK4819 : RX_NINGUNO;
	case M_APRS: return hz >= 28000000u ? (bk ? RX_BK4819 : RX_NINGUNO) : hz >= 2300000u ? RX_SI4732 : RX_NINGUNO;      /* en onda corta, a 300 bd en banda lateral */
	case M_WFM: return hz >= 64000000u && hz <= 108000000u ? RX_SI4732 : RX_NINGUNO;
	case M_AM: return si_am ? RX_SI4732 : bk ? RX_BK4819 : RX_NINGUNO;      /* la onda corta, siempre por el receptor de onda corta */
	/* Banda lateral y telegrafía: de 10 m arriba, el BK4819 (como el DM-32, que lleva un chip de la misma familia), por
	 * la misma antena con la que se emite; por debajo, el receptor de onda corta */
	case M_LSB: case M_USB: case M_CW: return hz >= 28000000u ? (bk ? RX_BK4819 : RX_NINGUNO) : si_am ? RX_SI4732 : RX_NINGUNO;
	default: return RX_NINGUNO;
	}
}
int modo_vale(uint32_t hz, modo_t m) { return receptor_de(hz, m) != RX_NINGUNO; }

/* 10 m, que el plan de 2 m y 70 cm (bandplan.c, el mismo del DM-32) no trae. En kHz, por la portadora. Lo que no está
 * no es para esta radio: banda lateral, modos estrechos, balizas (28,190-28,225), satélites (29,300-29,510) y guarda. */
static const struct { uint16_t de, a; uint8_t que, donde; } diez[] = {
	{ 28000, 28070, BP_CW, T },                     /* telegrafía, 200 Hz: igual en las tres regiones */
	{ 29100, 29200, BP_FM, R1 },                    /* R1: FM símplex, canales de 10 kHz */
	{ 29200, 29300, BP_FM | BP_DATA, R1 | R2 },     /* todos los modos, 6 kHz; estaciones de datos automáticas */
	{ 29100, 29300, BP_FM | BP_DATA, R3 },          /* R3: todos los modos, 6 kHz */
	{ 29520, 29700, BP_FM, R1 | R2 },               /* entradas de repetidor, llamada en 29,600 y salidas */
	{ 29510, 29700, BP_FM, R3 },
};
static int dentro(uint32_t hz, uint32_t de, uint32_t a) { return hz >= de && hz <= a; }

permiso_t tx_permiso(uint32_t hz, uint32_t ancho, tx_tipo_t que)
{
	const uint32_t m = ancho / 2;
	const int r = region, k = que == TX_CW ? BP_CW : que == TX_DATOS ? BP_DATA : BP_FM;
	if (hz < m || hz > 0xFFFFFFFFu - m) return TX_FUERA;
	if (dentro(hz, 50000000u, r == 1 ? 52000000u : 54000000u) || (r == 1 && dentro(hz, 70150000u, 70250000u))) return TX_EQUIPO;
	if (dentro(hz, 28000000u, 29700000u)) {
		if (hz - m < 28000000u || hz + m > 29700000u) return TX_SEGMENTO;      /* la señal entera, dentro de la banda */
		for (unsigned i = 0; i < sizeof diez / sizeof diez[0]; i++)
			if (aqui(diez[i].donde) && (diez[i].que & k) && dentro(hz, diez[i].de * 1000u, diez[i].a * 1000u)) return TX_SI;
		return TX_SEGMENTO;
	}
	if (cb_en_banda(hz)) {          /* CB-27: sus canales, FM y datos con sus límites; sin la conformidad, solo recepción */
		if (que == TX_CW) return TX_SEGMENTO;
		const cb_permiso_t c = cb_permiso(hz, CB_FM, 0, CB27_CONFORME);
		return c == CB_SI ? TX_SI : c == CB_SIN_CE ? TX_CB : TX_SEGMENTO;
	}
	/* 17, 15 y 12 m, dentro del rango de emisión de fábrica (18 a 32 MHz): telegrafía en sus tramos (los comunes a las tres
	 * regiones del plan de la IARU), tras medir. Fábrica dio ahí un segundo armónico de solo −20 a −26 dBc (DESMONTAJES.md):
	 * puede hacer falta un filtro paso bajo. Manuel, 2026-12-30 */
	static const struct { uint32_t de, a, cw; } hf[] = { { 18068000u, 18168000u, 18095000u }, { 21000000u, 21450000u, 21070000u }, { 24890000u, 24990000u, 24915000u } };
	for (unsigned i = 0; i < sizeof hf / sizeof hf[0]; i++) if (dentro(hz, hf[i].de, hf[i].a)) {
		if (que != TX_CW) return TX_SEGMENTO;
		return hz - m >= hf[i].de && hz + m <= hf[i].cw ? TX_MEDIR : TX_SEGMENTO;
	}
	if (hz < 28000000u) {           /* el transmisor empieza en 18 MHz: por debajo no se emite */
		const int b = banda_de(hz);
		const uint8_t mo = banda(b)->modo;
		return que == TX_CW && (mo == M_LSB || mo == M_USB || mo == M_CW) ? TX_EQUIPO : TX_FUERA;
	}
	if (!region_ham(r, hz)) return TX_FUERA;
	if (!region_ham(r, hz - m) || !region_ham(r, hz + m) || !bandplan_ok(r, hz, k, 0, que == TX_DATOS, 0)) return TX_SEGMENTO;
	return hz < 200000000u ? TX_SI : TX_MEDIR;
}
permiso_t tx_permiso_voz(uint32_t hz, uint32_t ancho, int voice_alert)
{
	const permiso_t p = tx_permiso(hz, ancho, TX_FM);
	return p == TX_SEGMENTO && bandplan_voice_alert(hz, 0, BP_FM, 0, voice_alert) ? TX_SI : p;
}
const char *tx_motivo(permiso_t p, tx_tipo_t que)
{
	static const char *const t[] = { "TX BAND", "RX ONLY", "NO TX: RADIO", "NO FM HERE", "TX UNTESTED", "CB: RX ONLY" }, *const no[] = { "NO FM HERE", "NO DATA HERE", "NO CW HERE" };
	if (p == TX_SEGMENTO && (unsigned)que < 3) return no[que];
	return (unsigned)p < sizeof t / sizeof t[0] ? t[p] : "RX ONLY";
}
nav_t nav_en(uint32_t hz)      /* el localizador del ILS: de 108,10 a 111,95, con la décima impar */
{
	if (hz < 108000000u || hz > 117975000u) return NAV_NO;
	return hz < 112000000u && hz / 100000u % 2u ? NAV_ILS : NAV_VOR;
}

/* ARS, el desplazamiento automático de repetidores: las salidas de repetidor de cada región, en kHz, y el desplazamiento
 * de la entrada. Planes de banda de la IARU (R1), del ARRL (R2) y de Australia (R3; Japón: 70 cm). Por confirmar con
 * los repetidores de cada país: los hay fuera de estos tramos y con otros desplazamientos */
static const struct { uint32_t de, a; int32_t despl; uint8_t donde; } salidas[] = {
	{ 29620, 29690, -100000, R1 | R2 | R3 },        /* 10 m */
	{ 51810, 51990, -600000, R1 },                  /* 6 m */
	{ 145600, 145794, -600000, R1 },                /* 2 m: RV48 a RV63 */
	{ 438650, 439425, -7600000, R1 },               /* 70 cm */
	{ 145100, 145499, -600000, R2 },
	{ 146610, 146999, -600000, R2 },
	{ 147000, 147399, 600000, R2 },
	{ 442000, 444999, 5000000, R2 },
	{ 447000, 449999, -5000000, R2 },
	{ 146600, 146999, -600000, R3 },
	{ 147000, 147399, 600000, R3 },
	{ 439000, 439999, -5000000, R3 },
};
int ars_despl(uint32_t hz, int32_t *despl)
{
	for (unsigned i = 0; i < sizeof salidas / sizeof salidas[0]; i++)
		if (aqui(salidas[i].donde) && dentro(hz, salidas[i].de * 1000u, salidas[i].a * 1000u + 999u)) { *despl = salidas[i].despl; return 1; }
	*despl = 0;
	return 0;
}
