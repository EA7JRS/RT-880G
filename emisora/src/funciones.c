/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "funciones.h"
const char *const fn_nombre[N_FN] = { "OFF", "BCN", "MSG", "S.LIST", "MAP", "BEACON", "WRITE", "WX", "DIGI", "GO TO", "A/B", "BAND", "MODE", "VFO/MR", "STEP", "TONE",
	"OFFSET", "SQL", "SCAN", "FM", "AIR", "MARINE", "COMPASS", "GPS", "ALT", "CLOCK", "N-UP", "SAT", "ROTOR", "VOR", "SETTINGS",
	"SEARCH", "THEME", "LOCK", "ABOUT", "KEYS", "SAME", "EPIRB", "DSC", "DIAG", "SETUP", "F MENU" };
const char *const fn_titulo[4] = { "APRS", "RADIO", "NAV", "SYSTEM" };
const uint8_t fn_pagina[4][12] = {
	{ FN_BCN, FN_MSG, FN_SLIST, FN_MAP, FN_BEACON, FN_WRITE, FN_WX, FN_DIGI, FN_GOTO, FN_NADA, FN_SETAPRS, FN_NADA },
	{ FN_AB, FN_BAND, FN_MODE, FN_VFOMR, FN_STEP, FN_TONE, FN_OFFSET, FN_SQL, FN_SCAN, FN_FM, FN_AIR, FN_MARINE },
	{ FN_COMPASS, FN_GPS, FN_ALT, FN_CLOCK, FN_NUP, FN_GOTO, FN_SAT, FN_ROTOR, FN_VOR, FN_NADA, FN_MAP, FN_NADA },
	{ FN_SETTINGS, FN_SEARCH, FN_THEME, FN_LOCK, FN_KEYS, FN_ABOUT, FN_SAME, FN_EPIRB, FN_DSC, FN_NADA, FN_DIAG, FN_NADA },
};
int fn_hecha(int f)
{
	switch (f) {
	case FN_MAP: case FN_DIGI: case FN_SQL: case FN_SCAN: case FN_SAT: case FN_ROTOR: case FN_VOR: case FN_SAME: case FN_EPIRB: case FN_DSC: case FN_DIAG: return 0;
	default: return f > FN_NADA && f < N_FN;
	}
}
