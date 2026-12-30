/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "cb27.h"

/* Tabla 1 de EN 300 433: los 40 canales CEPT, en kHz. No van en orden: el 23 está entre el 25 y el 26, y faltan 26,995,
 * 27,045, 27,095, 27,145 y 27,195, que son de radiocontrol */
static const uint16_t canal_khz[CB_CANALES] = {
	26965 - 26000, 26975 - 26000, 26985 - 26000, 27005 - 26000, 27015 - 26000, 27025 - 26000, 27035 - 26000, 27055 - 26000,
	27065 - 26000, 27075 - 26000, 27085 - 26000, 27105 - 26000, 27115 - 26000, 27125 - 26000, 27135 - 26000, 27155 - 26000,
	27165 - 26000, 27175 - 26000, 27185 - 26000, 27205 - 26000, 27215 - 26000, 27225 - 26000, 27255 - 26000, 27235 - 26000,
	27245 - 26000, 27265 - 26000, 27275 - 26000, 27285 - 26000, 27295 - 26000, 27305 - 26000, 27315 - 26000, 27325 - 26000,
	27335 - 26000, 27345 - 26000, 27355 - 26000, 27365 - 26000, 27375 - 26000, 27385 - 26000, 27395 - 26000, 27405 - 26000,
};

uint32_t cb_hz(int c) { return c >= 1 && c <= CB_CANALES ? (26000u + canal_khz[c - 1]) * 1000u : 0; }
int cb_canal(uint32_t hz)
{
	for (int c = 1; c <= CB_CANALES; c++) if (cb_hz(c) == hz) return c;
	return 0;
}
int cb_en_banda(uint32_t hz) { return hz >= 26960000u && hz <= 27410000u; }
uint32_t cb_tope_mw(cb_mod_t m) { return m == CB_FM ? CB_FM_MW : m == CB_AM ? CB_AM_MW : m == CB_SSB ? CB_SSB_MW : 0; }
int cb_espuria_ddbm(uint32_t f, uint32_t canal_hz, int emite)
{
	if ((f > canal_hz ? f - canal_hz : canal_hz - f) <= 25000u) return 0;
	/* tabla 4: las bandas de radiodifusión, más estrictas (también en espera, igual que la tabla 2) */
	const int difusion = (f >= 47000000u && f <= 74000000u) || (f >= 87500000u && f <= 118000000u)
		|| (f >= 174000000u && f <= 230000000u) || (f >= 470000000u && f <= 862000000u);
	if (emite) return difusion ? -540 : f <= 1000000000u ? -360 : -300;
	return f <= 1000000000u ? -570 : -470;
}

/* 10·log10(mw) en décimas de dB, redondeado hacia arriba (el límite que sale nunca es más flojo que el de la norma), sin
 * coma flotante: dos cifras significativas, de abajo arriba, y la tabla de 10·log10(10..99) */
static int ddbm(uint32_t mw)
{
	static const uint8_t t[90] = { 0, 5, 8, 12, 15, 18, 21, 24, 26, 28, 31, 33, 35, 37, 39, 40, 42, 44, 45, 47, 48, 50, 51, 52, 54, 55, 56, 57, 58, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 70, 71, 72, 73, 74, 75, 75, 76, 77, 78, 78, 79, 80, 80, 81, 82, 82, 83, 84, 84, 85, 86, 86, 87, 87, 88, 89, 89, 90, 90, 91, 91, 92, 92, 93, 93, 94, 94, 95, 95, 96, 96, 97, 97, 98, 98, 99, 99, 100, 100 };
	int d = 100;
	if (mw < 10u) return mw ? (int)t[mw * 10u - 10u] : 0;
	while (mw >= 100u) { mw = (mw + 9u) / 10u; d += 100; }
	return d + t[mw - 10u];
}
int cb_armonico_ddbc(uint32_t canal_hz, int n, uint32_t mw)
{
	if (n < 2 || !mw) return 0;
	return cb_espuria_ddbm(canal_hz * (uint32_t)n, canal_hz, 1) - ddbm(mw);
}

cb_permiso_t cb_permiso(uint32_t hz, cb_mod_t m, uint32_t mw, int conforme)
{
	if (!cb_canal(hz)) return CB_NO_CANAL;
	if (!cb_tope_mw(m)) return CB_NO_MODO;
	if (mw > cb_tope_mw(m)) return CB_POTENCIA;
	return conforme ? CB_SI : CB_SIN_CE;
}
const char *cb_motivo(cb_permiso_t p)
{
	static const char *const t[] = { "CB TX", "NO CB CH", "NO CB MODE", "CB: 4 W MAX", "CB: RX ONLY" };
	return (unsigned)p < sizeof t / sizeof t[0] ? t[p] : "CB: RX ONLY";
}
