/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdint.h>
#define SIM_LADO 24
typedef struct { uint16_t c[16]; uint8_t a[16]; uint8_t px[SIM_LADO * SIM_LADO / 2]; } simbolo_t;      /* 16 colores con transparencia */
extern const int n_simbolos;
extern const uint8_t simbolo_clave[][2];        /* tabla (0 primaria, 1 alternativa) y código */
extern const simbolo_t simbolos[];
