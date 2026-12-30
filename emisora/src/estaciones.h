/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Estaciones y objetos oídos. El tiempo, en segundos desde el encendido: no depende de tener hora. */
#pragma once
#include <stdint.h>
#include "aprs_fmt.h"

#define N_EST 24
enum { EST_OBJ = 1, EST_MSG = 2, EST_CALC = 4, EST_EMERG = 8, EST_FAV = 16, EST_IS = 32, EST_RNG = 64, EST_VA = 128 };
/* OBJ objeto o ítem · MSG admite mensajes · CALC rumbo y velocidad calculados de dos posiciones · FAV no se borra sola ·
 * IS la trajo un iGate desde internet: no se ha oído por radio */
typedef struct {
	char call[10], via[10]; /* via: último digipeater; "" oída directa */
	char dueno[10];         /* de un objeto: quién lo puso */
	char texto[44];
	const char *dev;
	int32_t lat, lon;       /* 1e-5 grados; APRS_NOPOS sin posición */
	uint32_t oida_s, pos_s;
	int16_t alt;            /* m; -32768 ninguna */
	int16_t rumbo, vel;     /* grados, km/h; -1 no se sabe */
	int16_t wx_temp, wx_dir, wx_wind, wx_gust, wx_hum, wx_press, wx_rain;  /* como en aprs_fmt.h */
	uint16_t huella, veces;
	char sim_t, sim_c;
	uint8_t mice, fl;
} estacion_t;
typedef struct { estacion_t e[N_EST]; uint8_t n;  uint8_t nueva; /* la última oída no estaba en la lista (no vale veces == 1: una repetida por un digipeater no suma) */ } est_t;

enum { ORD_HORA, ORD_DIST, ORD_CALL, N_ORD };

/* Apunta una trama. huella: la de la trama sin su ruta (la misma repetida por un digipeater no cuenta dos veces). 0 si no
 * deja nada en la lista. */
estacion_t *est_oida(est_t *t, const aprs_pkt_t *p, uint16_t huella, uint32_t ahora_s);
int est_orden(const est_t *t, int orden, int hay_pos, int32_t lat, int32_t lon, uint8_t idx[N_EST]);
int est_busca(const est_t *t, const char *call);        /* índice, -1 si no está; no mira objetos */
int est_wx(const estacion_t *e);                        /* 1: tiene datos del tiempo */
void est_quita(est_t *t, int i);
