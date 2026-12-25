/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las pantallas. Solo leen: no cambian nada de lo que muestran. */
#pragma once
#include "baliza.h"
#include "lienzo.h"
#include "vfo.h"

enum { P_OPERACION, P_BRUJULA, P_GPS, P_RELOJ, P_BALIZA, N_PANTALLAS };
enum { TEMA_OSCURO, TEMA_CLARO, TEMA_NOCHE, N_TEMAS };

typedef struct {
	uint8_t cual, tema;
	const vfo_t *vfo;
	const baliza_t *bcn;
	int dbm;                /* del VFO activo */
	uint8_t abierto;        /* hay señal: silenciador abierto */
	uint8_t bateria;        /* 0 a 100 */
	uint8_t tx_abierta;     /* 0: TX cerrada por el firmware (hasta superar la puerta P3) */
	int8_t huso;            /* horas respecto a UTC, para la hora local */
	uint8_t rumbo_arriba;
	struct { char nombre[10]; int32_t lat_e5, lon_e5; uint8_t hay; } destino;       /* STN: hacia dónde */
} vista_t;

void pantalla(lienzo_t *l, const void *vista);
