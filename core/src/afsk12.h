/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Demodulador AFSK 1200 (Bell 202, el del APRS de VHF) para señal débil. Audio a 12 000 muestras por segundo, plano o
 * con desénfasis, en enteros: da lo mismo en el PC que en la radio.
 *
 * Cómo: un paso-banda estrecho y largo; cada tono mezclado a cero y filtrado con una raíz de coseno alzado; siete
 * decisores a la vez (uno con cada tono medido contra su propio pico y valle, y seis con el espacio pesado de 0,5 a 4
 * veces, para el audio con los tonos descompensados), cada uno con su reloj de bit. Cada decisor guarda la trama en
 * crudo y lo poco fiable que fue cada bit: si el CRC no cuadra, prueba a cambiar los menos fiables (uno o dos de los doce
 * peores, o tres de los ocho peores) y solo da por buena la que, además de cuadrar, tiene pinta de trama APRS. FX.25 e
 * IL2P, por el primer decisor, con ax25.c.
 *
 * Medido con el WA8LMF TNC Test CD: docs/pruebas/APRS-SENAL-DEBIL.md. */
#pragma once
#include <stdint.h>

#define AFSK12_FS 12000
#define AFSK12_ESPERA 15360
typedef void (*afsk12_fn)(const uint8_t *trama, int len, int corregida);       /* AX.25 sin FCS; corregida: no llegó limpia */
typedef struct { uint32_t tramas, limpias, por_confianza, por_fec, repetidas, intentos, sin_sitio, de[3]; } afsk12_cuenta_t;        /* de[]: arregladas cambiando 1, 2 y 3 bits */
extern afsk12_cuenta_t afsk12_cuenta;

void afsk12_inicio(afsk12_fn cb);
void afsk12_muestras(const int16_t *x, int n);    /* audio a 12 000 muestras por segundo */
/* Las tramas que no cuadraron esperan a que se prueben sus bits dudosos, que es largo: se hace aquí, a trozos, para que
 * el bucle siga atendiendo a lo demás. Se llama desde el mismo sitio que afsk12_muestras (no desde una interrupción),
 * tras cada bloque de audio; `bits` es lo más que puede gastar esta vez (cada prueba gasta los bits de la trama). Devuelve 1
 * si quedan pruebas por hacer. Una trama arreglada así no sale en el acto: espera 1,3 s de audio (AFSK12_ESPERA muestras),
 * por si era un pedazo de otra que acaba llegando limpia */
int afsk12_trabaja(int bits);
int afsk12_ocupado(void);               /* está entrando una trama: desde sus banderas hasta un octavo de segundo después */
