/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las pantallas. Solo leen: no cambian nada de lo que muestran. */
#pragma once
#include "aprs.h"
#include "editor.h"
#include "lienzo.h"
#include "vfo.h"

enum { P_OPERACION, P_BRUJULA, P_GPS, P_RELOJ, P_BALIZA, P_ESTACIONES, P_FICHA, P_MENSAJES, P_CHARLA, P_ESCRIBIR, P_RAPIDOS, N_PANTALLAS };
enum { TEMA_OSCURO, TEMA_CLARO, TEMA_NOCHE, N_TEMAS };

typedef struct {
	uint8_t cual, tema;
	const vfo_t *vfo;
	const aprs_t *aprs;
	int dbm;                /* del VFO activo */
	uint8_t abierto;        /* hay señal: silenciador abierto */
	uint8_t bateria;        /* 0 a 100 */
	uint8_t tx_abierta;     /* 0: TX cerrada por el firmware (hasta superar la puerta P3) */
	int8_t huso;            /* horas respecto a UTC, para la hora local */
	uint8_t rumbo_arriba;
	struct { char nombre[10]; int32_t lat_e5, lon_e5; uint8_t hay; } destino;       /* STN: hacia dónde */
	uint8_t sel;            /* fila elegida: estaciones, conversaciones o textos rápidos */
	uint8_t orden;          /* ORD_*, de las estaciones */
	uint8_t boton;          /* el elegido de los tres de abajo */
	char con[10];           /* ficha, conversación y destinatario */
	uint8_t con_obj;        /* la ficha es de un objeto */
	const editor_t *ed;
} vista_t;

extern const char *const textos_rapidos[];
extern const int n_rapidos;
void pantalla(lienzo_t *l, const void *vista);
