/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Por dónde hemos ido: puntos separados; al llenarse, se queda con uno de cada dos y dobla la separación */
#pragma once
#include <stdint.h>
#define N_RASTRO 64
typedef struct { struct { int32_t la, lo; } p[N_RASTRO]; uint8_t n; uint32_t sep_m; } rastro_t;
void rastro_tic(rastro_t *r);
