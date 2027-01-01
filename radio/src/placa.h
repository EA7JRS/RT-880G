/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La placa de la RT-880G para la emisora (radio/src/placa.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lienzo.h"
#include "nor.h"
#include "lineal.h"

void placa_inicio(void);
void placa_pantalla(void);
void placa_luz(bool encendida);
void placa_dormir(void);                 /* pantalla en reposo (reposo.h) */
void placa_despertar(void);
void placa_envia(int x, int y, int w, int h, const color_t *px, int salto, void *ctx);
uint32_t placa_teclas(int lateral_adc);                 /* un bit por tecla de teclas.h */
/* oye: ese modo va por el BK4819; l: AM, banda lateral o telegrafía (0, FM) */
bool placa_sintoniza(uint32_t hz, bool oye, const lineal_t *l, bool plano, int trim);     /* false: no se recibe ahí (modo o ruta); plano: el audio sin los filtros del chip (APRS); trim: Freq trim, décimas de ppm */
typedef struct { uint16_t ruido, glitch, snr; int16_t suelo, ganancia; } placa_rx_t;      /* suelo: canal vacío aprendido (dBm) */
/* sql: el ajuste Squelch, 0 (abierto) a 9 */
int placa_sin_rx(void);                  /* por qué no hay receptor: 0 lo hay, 1 sin ruta (o no toca), 2 el chip no sintoniza, 3 no entra en AM / banda lateral */
int placa_prueba_am(unsigned ms);        /* AM filter = Test: pasa de receta cada 6 s. Devuelve la que suena, de 1 en adelante; 0, no hay prueba */
bool placa_nivel(int *dbm, bool *abierto, int sql, placa_rx_t *rx);
void placa_altavoz(bool suena);
void placa_audio_si(bool si);                          /* audio del SI4732 (true) o del BK4819 */
void placa_altavoz_si(bool suena);                      /* altavoz con el SI4732 */
void placa_led(bool verde);                             /* el rojo, siempre apagado: no hay emisión */
int placa_bateria(int adc);                             /* 0 a 100; −1 sin medida */
int placa_bateria_dv(int adc);                          /* decivoltios; −1 sin medida */
#define BATERIA_GUARDA_DV 70                            /* por debajo de 7,0 V (3,5 V por celda) no se escribe la flash */
void placa_nor_escritura(bool si);                     /* deja pasar las órdenes de escritura de la flash (solo en nuestras zonas) */
extern const nor_bus_t placa_nor;
