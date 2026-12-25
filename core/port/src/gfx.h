/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo único que ssdv.c usa del dibujo de WAVE-X+: el color de un punto, el mismo RGB565 de nuestra pantalla. */
#pragma once
#include <stdint.h>
typedef uint16_t color_t;
#define RGB(r, g, b) ((color_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | (b) >> 3))
