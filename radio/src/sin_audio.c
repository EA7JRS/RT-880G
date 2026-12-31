/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* En la RT-880G aún no llega audio a este decodificador (DSC de onda media y corta: falta el SI4732 en onda corta).
 * Lo que la emisora le pregunta sigue contestando: nada oído */
#include "dschf.h"

const uint32_t dschf_hz[DSCHF_N] = { 2187500u, 4207500u, 6312000u, 8414500u, 12577000u, 16804500u };      /* las de dschf.c */
dschf_stats_t dschf_stats;
void dschf_inicio(int centro_hz) { (void)centro_hz; }
void dschf_muestras(const int16_t *x, int n) { (void)x; (void)n; }
void dschf_segundo(uint32_t s) { (void)s; }
int dschf_ocupado(void) { return 0; }
