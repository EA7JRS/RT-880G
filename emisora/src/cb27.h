/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* CB-27: los 40 canales CEPT y los límites de ETSI EN 300 433 V2.1.1 (docs/CB27.md). Solo la lógica: la emisión en la CB
 * queda cerrada mientras CB27_CONFORME sea 0, es decir, hasta que el equipo con este firmware tenga su evaluación de
 * conformidad con esa norma (Manuel, 2026-12-30: «lo dejamos preparado para que cumpla»). */
#pragma once
#include <stdint.h>

#ifndef CB27_CONFORME
#define CB27_CONFORME 0         /* 1 solo con la declaración de conformidad del equipo con EN 300 433 */
#endif

#define CB_CANALES   40
#define CB_SEP_HZ    10000u     /* 4.4: separación de canales */
#define CB_ERROR_HZ  600u       /* 7.1.3: error de frecuencia */
#define CB_DESV_HZ   2000u      /* 7.3.3: desviación máxima en FM */
#define CB_FM_MW     4000u      /* 7.2.3: potencia de portadora en FM */
#define CB_AM_MW     4000u      /*        y en AM (doble banda lateral) */
#define CB_SSB_MW    12000u     /*        potencia de cresta en banda lateral */
#define CB_ADY_NW    20000u     /* 7.4.3: potencia en el canal adyacente y en el siguiente: 20 µW */

typedef enum { CB_FM, CB_AM, CB_SSB, CB_OTRA } cb_mod_t;       /* F3E/G3E, A3E, J3E; el resto, nada */
typedef enum {
	CB_SI,
	CB_NO_CANAL,    /* no es la frecuencia central de un canal CEPT */
	CB_NO_MODO,     /* telegrafía u otra modulación: la norma no la recoge */
	CB_POTENCIA,    /* por encima del límite de la modulación */
	CB_SIN_CE,      /* el equipo aún no es conforme con EN 300 433 */
} cb_permiso_t;

uint32_t cb_hz(int canal);                      /* 1 a 40; 0 si no existe */
int cb_canal(uint32_t hz);                      /* el canal de esa frecuencia exacta; 0 si no lo es */
int cb_en_banda(uint32_t hz);                   /* 26,960 a 27,410 MHz */
uint32_t cb_tope_mw(cb_mod_t m);                /* la potencia máxima de esa modulación; 0 si no se puede */
cb_permiso_t cb_permiso(uint32_t hz, cb_mod_t m, uint32_t mw, int conforme);
const char *cb_motivo(cb_permiso_t p);          /* corto, para la pantalla */

/* Espurias (tablas 2 a 4 y 6 de la norma), en décimas de dBm, en el punto f_hz. emite: 1 transmitiendo, 0 en espera o
 * recibiendo. 0 dentro de ±2,5 anchuras de canal (25 kHz) del canal propio, donde la tabla no se aplica. */
int cb_espuria_ddbm(uint32_t f_hz, uint32_t canal_hz, int emite);
/* Lo que tiene que estar por debajo de la portadora el armónico n del canal, con mw de portadora: en décimas de dB */
int cb_armonico_ddbc(uint32_t canal_hz, int n, uint32_t mw);
