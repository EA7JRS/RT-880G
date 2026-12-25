/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "bandas.h"

const banda_t bandas[] = {
	{ "LW",     153000u,    279000u,    198000u,    9000u,  M_AM },
	{ "MW",     520000u,    1710000u,   738000u,    9000u,  M_AM },
	{ "80 m",   3500000u,   3800000u,   3650000u,   1000u,  M_LSB },
	{ "49 m",   5900000u,   6200000u,   6000000u,   5000u,  M_AM },
	{ "40 m",   7000000u,   7200000u,   7100000u,   1000u,  M_LSB },
	{ "41 m",   7200000u,   7450000u,   7300000u,   5000u,  M_AM },
	{ "31 m",   9400000u,   9900000u,   9600000u,   5000u,  M_AM },
	{ "30 m",   10100000u,  10150000u,  10110000u,  1000u,  M_CW },
	{ "20 m",   14000000u,  14350000u,  14200000u,  1000u,  M_USB },
	{ "17 m",   18068000u,  18168000u,  18130000u,  1000u,  M_USB },
	{ "15 m",   21000000u,  21450000u,  21250000u,  1000u,  M_USB },
	{ "CB",     26960000u,  27410000u,  27065000u,  10000u, M_FM },
	{ "10 m",   28000000u,  29700000u,  29600000u,  10000u, M_FM },
	{ "6 m",    50000000u,  52000000u,  51510000u,  10000u, M_FM },
	{ "4 m",    70150000u,  70250000u,  70200000u,  12500u, M_FM },
	{ "FM",     87500000u,  107950000u, 98000000u,  100000u, M_WFM },
	{ "NAV",    108000000u, 117975000u, 113000000u, 50000u, M_AM },
	{ "AIR",    117975000u, 137000000u, 121500000u, 25000u, M_AM },
	{ "2 m",    144000000u, 146000000u, 145500000u, 12500u, M_FM },
	{ "MARINE", 156000000u, 162050000u, 156800000u, 25000u, M_FM },
	{ "70 cm",  430000000u, 440000000u, 433500000u, 12500u, M_FM },
	{ "PMR",    446000000u, 446200000u, 446006250u, 12500u, M_FM },
};
const int n_bandas = sizeof bandas / sizeof bandas[0];

int banda_de(uint32_t hz)
{
	for (int i = 0; i < n_bandas; i++) if (hz >= bandas[i].de && hz <= bandas[i].a) return i;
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
	case M_LSB: case M_USB: case M_CW: return si_am ? RX_SI4732 : RX_NINGUNO;
	default: return RX_NINGUNO;
	}
}
int modo_vale(uint32_t hz, modo_t m) { return receptor_de(hz, m) != RX_NINGUNO; }

/* Donde se puede hacer FM. La señal entera ha de caber en uno: no vale con que quepa la portadora. */
static const struct { uint32_t de, a; permiso_t p; } fm[] = {
	{ 29100000u,  29200000u,  TX_SI },      /* 10 m: canales de FM de la Región 1 */
	{ 29520000u,  29700000u,  TX_SI },      /* 10 m: repetidores y llamada; 29,30-29,51 son satélites y 29,51-29,52, guarda */
	{ 144500000u, 146000000u, TX_SI },
	{ 430000000u, 432000000u, TX_MEDIR },
	{ 432500000u, 440000000u, TX_MEDIR },
};
static int dentro(uint32_t hz, uint32_t de, uint32_t a) { return hz >= de && hz <= a; }

permiso_t tx_permiso(uint32_t hz, uint32_t ancho)
{
	const uint32_t m = ancho / 2;
	if (hz < m || hz > 0xFFFFFFFFu - m) return TX_FUERA;
	if (dentro(hz, 50000000u, 52000000u) || dentro(hz, 70150000u, 70250000u)) return TX_EQUIPO;
	for (unsigned i = 0; i < sizeof fm / sizeof fm[0]; i++) if (hz - m >= fm[i].de && hz + m <= fm[i].a) return fm[i].p;
	if (dentro(hz, 28000000u, 29700000u) || dentro(hz, 144000000u, 146000000u) || dentro(hz, 430000000u, 440000000u)) return TX_SEGMENTO;
	return TX_FUERA;
}
const char *tx_motivo(permiso_t p)
{
	static const char *const t[] = { "TX BAND", "RX ONLY", "NO TX: RADIO", "NO FM HERE", "TX UNTESTED" };
	return (unsigned)p < sizeof t / sizeof t[0] ? t[p] : "RX ONLY";
}
nav_t nav_en(uint32_t hz)      /* el localizador del ILS: de 108,10 a 111,95, con la décima impar */
{
	if (hz < 108000000u || hz > 117975000u) return NAV_NO;
	return hz < 112000000u && hz / 100000u % 2u ? NAV_ILS : NAV_VOR;
}
