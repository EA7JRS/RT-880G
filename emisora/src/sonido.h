/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Qué filtro lleva cada modo. Una sola tabla: de los ajustes del menú a lo que hay que pedirle al procesador de sonido
 * (adsp y ecual, en core) y al receptor de onda corta. Sin nada de la placa. */
#pragma once
#include "ajustes.h"

typedef struct {
	uint8_t adsp;                   /* ADSP_*: limpio, o con muesca y reducción de ruido */
	uint8_t banda;                  /* lo que pide adsp_run(): 0 FM, 1 CW, 2 SSB 300-2700 Hz, 3 AM, 4 AM de 8,33 kHz */
	uint8_t cw_ancho, cw_tono;      /* los índices de adsp_cw() */
	uint8_t blanker, agc;           /* adsp_opts() */
	int8_t graves, agudos;          /* dB, para ecual_pon() */
	uint8_t si_am;                  /* SI4732, propiedad 0x3102: ancho de canal en AM */
	uint8_t si_ssb;                 /* SI4732 con el parche de SSB: ancho de audio */
	uint8_t altavoz;                /* 0: este modo no pasa por el procesador (datos, radio comercial) */
} sonido_t;
void sonido_de(const ajustes_t *a, modo_t m, uint32_t hz, sonido_t *s);
