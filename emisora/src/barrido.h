/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* SCOPE: la banda alrededor de una frecuencia, punto a punto. Hay un solo receptor: mientras barre no se oye nada, y
 * para escuchar hay que parar en la marca. Sin nada de la placa: pide una frecuencia y espera su nivel.
 * Lo que se ve solo cambia al acabar cada pasada: entre una y otra la pantalla no se toca, y no mete ruido en lo que se
 * está midiendo (ficha 06). */
#pragma once
#include <stdint.h>
#include "vfo.h"

#define BAR_N 101               /* puntos; el del medio es el centro */
#define BAR_FILAS 56            /* pasadas que guarda la cascada */
#define BAR_VANOS 6
#define BAR_TONOS 16            /* colores de la cascada */
#define BAR_VENTANA 55          /* dB que caben en la cascada y en la escala automática, desde 5 por debajo del ruido */

typedef struct {
	uint32_t centro;
	uint8_t vano;                   /* índice en bar_paso */
	uint8_t marca; int8_t ref;      /* ref: -1 ninguna */
	uint8_t pausa, oye, max, fija;  /* max: los picos no bajan; fija: escala de -130 a -40 dBm */
	uint8_t i;                      /* el punto que se está midiendo */
	uint8_t hay;                    /* ya hay una pasada entera que enseñar */
	uint16_t pasadas;
	int16_t ruido;                  /* dBm: la mediana, suavizada */
	uint8_t nuevo[BAR_N], ahora[BAR_N], pico[BAR_N];        /* dBm + 200; 0: sin medir */
	uint8_t canal[BAR_N];           /* la memoria que cae en ese punto, + 1 */
	uint8_t agua[BAR_FILAS][(BAR_N + 1) / 2], arriba, n_agua;       /* 4 bits por punto; arriba: la fila más nueva */
} barrido_t;

/* Uno solo, y fuera del estado de la emisora: en la radio comparte memoria con los decodificadores (radio.ld), así que
 * solo vale mientras se ve SCOPE. mando.c lo abre de nuevo cada vez que se entra */
extern barrido_t barrido_mem;
extern const uint32_t bar_paso[BAR_VANOS];              /* Hz entre puntos */
extern const char *const bar_nombre[BAR_VANOS];         /* lo que se ve a cada lado del centro */

void barrido_abre(barrido_t *b, uint32_t hz, const memoria_t *mem, int n);      /* centrado en hz; conserva el vano */
void barrido_centra(barrido_t *b, uint32_t hz, const memoria_t *mem, int n);    /* empieza de nuevo */
int barrido_vano(barrido_t *b, int dir, const memoria_t *mem, int n);           /* más ancho o más estrecho, sobre la marca; 0: no hay más */
void barrido_mueve(barrido_t *b, int dir, const memoria_t *mem, int n);         /* un cuarto de ventana */
uint32_t barrido_hz(const barrido_t *b, int i);
int barrido_dbm(const barrido_t *b, int i);             /* de la última pasada entera; -200 sin medir */
/* Qué medir ahora. 0: nada (en pausa o escuchando). El nivel se da con barrido_nivel(), con esa misma frecuencia. */
int barrido_pide(const barrido_t *b, uint32_t *hz);
int barrido_nivel(barrido_t *b, uint32_t hz, int dbm);  /* 1: ha acabado una pasada, hay algo nuevo que pintar */
int barrido_senal(const barrido_t *b, int i);           /* un pico 10 dB por encima del ruido */
int barrido_salta(barrido_t *b, int dir);               /* la marca, a la señal siguiente; 0: no hay otra */
void barrido_borra_picos(barrido_t *b);
int barrido_tono(const barrido_t *b, int fila, int i);  /* cascada: 0 a BAR_TONOS - 1; fila 0, la más nueva */
