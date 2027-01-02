/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que se puede poner en una tecla o en el menú F. El número se guarda en los ajustes: las nuevas, al final. */
#pragma once
#include <stdint.h>
typedef enum {
	FN_NADA, FN_BCN, FN_MSG, FN_SLIST, FN_MAP, FN_BEACON, FN_WRITE, FN_WX, FN_DIGI, FN_GOTO, FN_AB, FN_BAND, FN_MODE, FN_VFOMR, FN_STEP, FN_TONE,
	FN_OFFSET, FN_SQL, FN_SCAN, FN_FM, FN_AIR, FN_MARINE, FN_COMPASS, FN_GPS, FN_ALT, FN_CLOCK, FN_NUP, FN_SAT, FN_ROTOR, FN_SETTINGS,
	FN_SEARCH, FN_THEME, FN_LOCK, FN_ABOUT, FN_KEYS, FN_SAME, FN_EPIRB, FN_DSC, FN_DIAG, FN_SETAPRS, FN_MENU, FN_MOB, FN_WATCH, FN_ASL, FN_ACARS, N_FN
} funcion_t;
extern const char *const fn_nombre[N_FN];
extern const uint8_t fn_pagina[4][12];          /* en el orden del teclado: 1 a 9, *, 0, # */
extern const char *const fn_titulo[4];
int fn_hecha(int f);                            /* 0: aún no está programada */
