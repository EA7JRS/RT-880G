/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las pantallas. Solo leen: no cambian nada de lo que muestran. */
#pragma once
#include "ajustes.h"
#include "altura.h"
#include "aprs.h"
#include "editor.h"
#include "funciones.h"
#include "lienzo.h"
#include "rastro.h"
#include "vfo.h"

enum { P_OPERACION, P_BRUJULA, P_GPS, P_RELOJ, P_BALIZA, P_ESTACIONES, P_FICHA, P_MENSAJES, P_CHARLA, P_ESCRIBIR, P_RAPIDOS, P_ALTURA, P_FMENU, P_AJUSTES, P_GRUPO, P_BUSCA, P_ACERCA, P_MAPA, N_PANTALLAS };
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
	const char *titulo;     /* P_ESCRIBIR: lo que se escribe, si no es un mensaje */
	uint8_t solo_wx;        /* S.LIST: solo estaciones meteorológicas */
	uint8_t desliza;        /* conversación: mensajes que quedan por debajo */
	const ajustes_t *aj;
	const altura_t *alt;
	uint8_t fpag, asigna;   /* menú F: página; función por asignar a una tecla */
	uint8_t grupo, edita;   /* ajustes: grupo abierto; 1 cambiando el valor */
	char busca[10];
	uint8_t bloqueo;
	char aviso[28];         /* "" ninguno */
	const rastro_t *rastro;
	uint8_t alcance;        /* mapa: índice en alcance_m */
	uint32_t mob_s;         /* mapa y brújula: desde cuándo, si es de esta vez */
	uint8_t pregunta;       /* el aviso espera OK o BACK */
} vista_t;

extern const uint32_t alcance_m[];
extern const int n_alcances;
extern const char *const textos_rapidos[];
extern const int n_rapidos;
int lista_est(const vista_t *v, uint8_t idx[N_EST]);      /* las de S.LIST, en su orden */
void pantalla(lienzo_t *l, const void *vista);
