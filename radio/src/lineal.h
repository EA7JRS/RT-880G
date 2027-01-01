/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* AM, banda lateral y telegrafía con el BK4819 (de 28 MHz arriba): dónde va el oscilador, qué filtro, el control de
 * ganancia y el silenciador. La receta es la de WAVE-X+ (src/rf.c), donde está probada en el DM-32, con dos cambios: la
 * ganancia automática del chip, parada (0x7E), que si no se pelea con la nuestra; y el silenciador de banda lateral
 * cuenta desde el canal vacío aprendido, porque en esta radio el vacío con antena marca −84 dBm. C puro: lo prueba
 * radio/test/test_lineal.c en el PC. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "ajustes.h"

typedef struct {
	uint32_t lo_hz;         /* el oscilador; el dial va aparte */
	uint16_t r43, r47;      /* filtro y salida de audio */
	bool fi_cero;           /* frecuencia intermedia a cero y AFC apagado: banda lateral y telegrafía */
	bool de_fabrica;        /* AM como la 1.16: el filtro de la FM, la ganancia automática del chip debajo de la nuestra y el AFC */
	bool prueba;            /* AM filter = Test: placa_prueba_am() va cambiando de receta */
} lineal_t;

/* Recetas de AM para probarlas en la radio sin cargar una versión por cada una (Manuel, 2027-01-01: en FM se oye el soplido
 * y en AM, nada). Van seguidas, LINEAL_PRUEBA_MS cada una, y la traza dice cuál va (rec N) y el audio que da (af) */
typedef struct { uint16_t r43, r47, r48, r7e, r2b, r3d; bool afc; } receta_t;
#define LINEAL_PRUEBA_MS 6000
extern const receta_t lineal_receta[];
extern const int lineal_recetas;

/* Hz que se aparta el oscilador del dial, hacia arriba en USB y hacia abajo en LSB. WAVE-X+ lleva 1500 de fábrica (y deja
 * elegir 0). Aquí 0: con conversión directa la nota es |señal − oscilador|, así que con 1500 los 300 y los 2700 Hz de la
 * voz caerían los dos en 1200. A cambio se oyen las dos bandas laterales. Comprobado
 * en la radio (Manuel, 2026-12-31): en USB, la portadora de un DM-32 en 144,050 da batido cero con el dial en 144,0497;
 * el chip no lleva desplazamiento propio */
#define LINEAL_BFO 0
bool lineal_de(modo_t m, uint32_t hz, const ajustes_t *a, lineal_t *l);        /* false: ese modo no va por aquí (FM, APRS) */

/* Control de ganancia y silenciador. Se empieza de cero en cada sintonía */
typedef struct {
	int8_t i;               /* escalón de ganancia (lineal_paso) */
	uint8_t lento, callado; /* cuenta de subida; lecturas que quedan sin hacer caso tras sintonizar */
	bool abierto;
	uint16_t antes, espera, cola_ms, suelo_t;
	int16_t suelo;          /* canal vacío aprendido; 0, sin leer */
} lineal_rx_t;
#define LINEAL_MS 20
extern const int lineal_pasos;
uint16_t lineal_palabra(int i);         /* 0x13 */
int lineal_db(int i);                   /* lo que atenúa, 0 o negativo */
void lineal_empieza(lineal_rx_t *r);
/* Una lectura cada LINEAL_MS: bruto = 0x67 (9 bits), ruido = 0x65. Devuelve si se oye; *dbm, el nivel con la ganancia
 * descontada. Si r->i cambia, hay que escribir lineal_palabra(r->i) en 0x13 */
bool lineal_lee(lineal_rx_t *r, bool ssb, int sql, unsigned bruto, int ruido, int *dbm);
