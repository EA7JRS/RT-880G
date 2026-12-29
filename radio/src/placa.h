/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La placa de la RT-880G para la emisora (radio/src/placa.c). */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lienzo.h"
#include "nor.h"

void placa_inicio(void);
void placa_pantalla(void);
void placa_luz(bool encendida);
void placa_envia(int x, int y, int w, int h, const color_t *px, int salto, void *ctx);
uint32_t placa_teclas(int lateral_adc);                 /* un bit por tecla de teclas.h */
bool placa_sintoniza(uint32_t hz, bool fm);             /* false: no se recibe ahí (modo o ruta) */
bool placa_nivel(int *dbm, bool *abierto);
void placa_altavoz(bool suena);
void placa_led(bool verde);                             /* el rojo, siempre apagado: no hay emisión */
int placa_bateria(int adc);                             /* 0 a 100; −1 sin medida */
extern const nor_bus_t placa_nor;
