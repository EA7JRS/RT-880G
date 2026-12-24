/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo único que pocsag.c y flex.c usan de la interfaz de WAVE-X+: la hora. */
#pragma once
#include <stdint.h>
typedef struct { uint8_t hour, minute; } radio_view_t;
extern radio_view_t rv;
