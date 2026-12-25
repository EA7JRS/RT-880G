/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La altitud del GPS en los últimos diez minutos */
#pragma once
#include <stdint.h>
#define N_ALT 60
#define ALT_NADA (-32768)
typedef struct { int16_t v[N_ALT]; uint8_t n; uint16_t ms; int32_t suma; uint8_t k; int16_t max, min; } altura_t;      /* en medios metros */
void altura_inicio(altura_t *a);
void altura_tic(altura_t *a, uint32_t ms);              /* apunta la media de cada 10 s; sin GPS, un hueco */
int altura_ritmo(const altura_t *a, int *m_min);        /* metros por minuto, del último medio minuto; 0 si aún no se sabe */
