/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Telegrafía A1A: la portadora, manipulada. Como en el DM-32 con WAVE-X+: las dos teclas laterales son el manipulador
 * (vertical: cualquiera de las dos; yámbico A o B: una los puntos y la otra las rayas, con el manipulador de
 * cwkeyer.c), el transmisor sigue arriba entre elementos y vuelve a recibir cuando pasa la pausa (semi break-in).
 * Aquí solo se decide cuándo hay portadora; la rampa de 5 ms de cada flanco la pone la placa en la potencia. */
#pragma once
#include <stdint.h>

#define CW_WPM_MIN 10
#define CW_WPM_MAX 30
typedef struct {
	uint8_t manip;          /* CWK_STRAIGHT, CWK_IAMBIC_A, CWK_IAMBIC_B */
	uint8_t wpm;            /* 10 a 30; el punto dura 1200 / wpm ms */
	uint8_t palas;          /* 1: al revés (lateral 1 rayas) */
	uint8_t peso;           /* índice: raya / punto de 2,5 a 4,5; 2 es 3,0 */
	uint8_t acs;            /* espaciado automático de letras */
	uint8_t pausa;          /* índice: 0,5 a 2 s de semi break-in */
	uint8_t local;          /* tono local: 0 no, 1 bajo, 2 medio, 3 alto */
	uint8_t practica;       /* suena y no sale nada */
} cw_cfg_t;

typedef enum { CW_RX, CW_ARRIBA, CW_ABAJO } cw_estado_t;        /* recibiendo; transmitiendo sin portadora; con portadora */
typedef struct {
	uint8_t tx;             /* el transmisor está arriba */
	uint8_t abajo;          /* el manipulador da señal ahora (salga o no) */
	uint8_t suena;          /* tono local: 0 nada, 1 a 3 el volumen */
	uint16_t queda_ms;      /* de pausa, antes de volver a recibir */
} cw_t;

void cw_config(const cw_cfg_t *c);              /* al arrancar y cada vez que cambia un ajuste */
uint16_t cw_pausa_ms(const cw_cfg_t *c);
/* Cada milisegundo o poco más, con lo que hay apretado. puede: ahí se puede emitir y la TX está abierta. */
cw_estado_t cw_tic(cw_t *k, const cw_cfg_t *c, uint32_t ms, int lat1, int lat2, int puede);
void cw_suelta(cw_t *k);                        /* se sale de la telegrafía: todo arriba ya */
