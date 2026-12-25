/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* VOR cercanos, y el radial en que deberíamos estar según el GPS */
#pragma once
#include <stdint.h>
typedef struct { char id[4]; char nombre[14]; uint16_t c50; int32_t lat, lon; } vor_est_t;      /* c50: kHz / 50 */
extern const vor_est_t vor_lista[];
extern const int n_vor_lista;
#define VOR_HZ(e) ((e)->c50 * 50000u)
int vor_cerca(int32_t la, int32_t lo, uint8_t *ix, int max);    /* los más cercanos, por distancia */
/* Décimas de grado magnético, desde la emisora. Con la declinación de hoy; muchas emisoras siguen con la de hace años,
 * y eso da 1 o 2 grados de diferencia. */
int vor_radial_gps(const vor_est_t *e, int32_t la, int32_t lo, double anno);
