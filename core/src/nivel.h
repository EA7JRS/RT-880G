/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lleva el audio a un nivel fijo antes de un demodulador, a 8 kHz y solo con enteros. El de APRS (afsk.c) trabaja con
 * enteros y con audio flojo pierde tramas: en el TNC Test CD, pista 2, con el audio a la cuarta parte lee la mitad. Sigue
 * el pico: sube en el acto, así que nada se recorta, y baja en un octavo de segundo (con medio segundo, tras una trama
 * fuerte se perdían las flojas: 909 tramas en vez de 940). No amplifica más de 64 veces. */
#pragma once
#include <stdint.h>
#define NIVEL_PICO 20000        /* adonde se lleva el pico */
#define NIVEL_MAX 64            /* lo más que amplifica */
typedef struct { int32_t pico; } nivel_t;
void nivel_inicio(nivel_t *n);
void nivel(nivel_t *n, int16_t *x, int len);    /* en el sitio */
