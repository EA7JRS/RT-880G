/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Memoria de trabajo del reductor de ruido espectral. En WAVE-X+ son 11 648 bytes, porque la comparte
 * con la voz digital; aquí no hay voz digital. Si no llegara, adsp.c no compila (_Static_assert). */
#pragma once
#include <stdint.h>
#define DVMEM_N 4128
enum { DV_NONE };
__attribute__((weak, aligned(8))) uint8_t dvmem[DVMEM_N];
__attribute__((weak)) uint8_t dvmem_owner;
