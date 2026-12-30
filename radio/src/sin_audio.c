/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* En la RT-880G aún no llega audio a estos decodificadores (DSC de onda media y corta y la identificación de VOR, que
 * van por la banda lateral y la AM, que la radio aún no recibe). Sin ellos quedan 6,4 KB de RAM para el de APRS de
 * 1200 bd, que sí recibe por PA5 (audio.c). Lo que la emisora les pregunta sigue contestando: nada oído */
#include "dschf.h"
#include "vorid.h"

const uint32_t dschf_hz[DSCHF_N] = { 2187500u, 4207500u, 6312000u, 8414500u, 12577000u, 16804500u };      /* las de dschf.c */
dschf_stats_t dschf_stats;
void dschf_inicio(int centro_hz) { (void)centro_hz; }
void dschf_muestras(const int16_t *x, int n) { (void)x; (void)n; }
void dschf_segundo(uint32_t s) { (void)s; }
int dschf_ocupado(void) { return 0; }
vorid_t vorid;
void vorid_inicio(void) { }
void vorid_muestras(const int16_t *x, int n) { (void)x; (void)n; }
