/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Satélites: el orden de los próximos pasos, el camino por el cielo y a dónde sintonizar. Los cálculos, en sats.c. */
#pragma once
#include <stdint.h>
#include "sats.h"
#define N_CAMINO 13
#define SAT_SALTO 400           /* Hz de desvío antes de volver a sintonizar */
#define SAT_VIEJO 14            /* días: elementos viejos */
typedef struct {
	uint8_t cual, hay;              /* satélite seguido; hay: ahora vale */
	look_t ahora;
	int16_t caz[N_CAMINO]; int8_t cel[N_CAMINO]; uint8_t n_camino;
	double base;                    /* el paso del que es el camino */
	int16_t ajuste_hz;
	uint32_t bajada, subida;        /* sintonizado */
	uint16_t ms;
} pasos_t;
double pasos_jd(void);                                  /* ahora, UTC; 0 sin fecha */
int pasos_orden(uint8_t *ix, double jd);                /* en curso, luego por venir, luego el resto */
void pasos_sigue(pasos_t *p, int cual);
void pasos_tic(pasos_t *p, uint32_t ms, int32_t la, int32_t lo);        /* un poco de cálculo cada vez */
