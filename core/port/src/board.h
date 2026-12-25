/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo único que analog.c usa de la placa: un contador para el VOX.
 * La capa de placa de la RT-880G ha de dar board_ticks() con estas mismas unidades. */
#pragma once
#include <stdint.h>
#define TICK_MS 84000u              /* cuentas por milisegundo, como en WAVE-X+ */
uint32_t board_ticks(void);
