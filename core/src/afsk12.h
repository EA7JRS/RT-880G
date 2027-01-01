/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Demodulador AFSK 1200 (Bell 202, el del APRS de VHF) para señal débil. Audio a 12 000 muestras por segundo, plano o
 * con desénfasis, en enteros: da lo mismo en el PC que en la radio.
 *
 * Cómo: un paso-banda estrecho y largo; cada tono mezclado a cero y filtrado con una raíz de coseno alzado; siete
 * decisores a la vez (uno con cada tono medido contra su propio pico y valle, y seis con el espacio pesado de 0,5 a 4
 * veces, para el audio con los tonos descompensados), cada uno con su reloj de bit. Cada decisor guarda la trama en
 * crudo y lo poco fiable que fue cada bit: si el CRC no cuadra, prueba a cambiar los menos fiables (uno o dos de los doce
 * peores, o tres de los ocho peores) y solo da por buena la que, además de cuadrar, tiene pinta de trama APRS. El reloj
 * de bit sigue la fase y el paso del emisor (aguanta un reloj de audio un 2,5 % rápido o lento). IL2P, en los siete
 * decisores y con los bits dudosos (solo vale con su CRC); FX.25 y las tramas largas, por el primer decisor, con ax25.c.
 *
 * Medido con el WA8LMF TNC Test CD: docs/pruebas/APRS-SENAL-DEBIL.md. */
#pragma once
#include <stdint.h>

#define AFSK12_FS 12000
#define AFSK12_ESPERA 15360
typedef void (*afsk12_fn)(const uint8_t *trama, int len, int corregida);       /* AX.25 sin FCS; corregida: no llegó limpia */
typedef struct { uint32_t tramas, limpias, por_confianza, por_fec, repetidas, intentos, sin_sitio, de[3]; } afsk12_cuenta_t;        /* de[]: arregladas cambiando 1, 2 y 3 bits */
extern afsk12_cuenta_t afsk12_cuenta;
/* En qué forma llegó una de las seis últimas tramas (por su FCS y su largo): RXK_AX25, RXK_FX25 o RXK_IL2P de ax25.h; −1,
 * ya no está. *como: 0 limpia, 1 cambiando sus bits dudosos, 2 por el Reed-Solomon. Una FX.25 que llega limpia sale en el
 * acto como AX.25, que es lo que lleva dentro, y solo se sabe que era FX.25 cuando acaba su bloque: hay que preguntarlo
 * AFSK12_TARDE_MS después */
#define AFSK12_TARDE_MS 2500
int afsk12_forma(uint16_t fcs, int len, int *como);

void afsk12_inicio(afsk12_fn cb);
void afsk12_muestras(const int16_t *x, int n);    /* audio a 12 000 muestras por segundo */
/* Las tramas que no cuadraron esperan a que se prueben sus bits dudosos, que es largo: se hace aquí, a trozos, para que
 * el bucle siga atendiendo a lo demás. Se llama desde el mismo sitio que afsk12_muestras (no desde una interrupción),
 * tras cada bloque de audio; `bits` es lo más que puede gastar esta vez (cada prueba gasta los bits de la trama). Devuelve 1
 * si quedan pruebas por hacer. Una trama arreglada así no sale en el acto: espera 1,3 s de audio (AFSK12_ESPERA muestras),
 * por si era un pedazo de otra que acaba llegando limpia */
int afsk12_trabaja(int bits);
/* Lo mismo para el FSK de dos niveles (G3RUH: el de 9600 y el de 4800), con lo que sale del discriminador a cinco
 * muestras por bit (48 000 y 24 000 por segundo). Un reloj y tres decisores, que cortan a distintas alturas; el reloj
 * aguanta un 1,5 %. Uno u otro: comparten
 * la memoria, la cuenta, afsk12_trabaja() y afsk12_ocupado() */
void g3ruh_inicio(afsk12_fn cb);
void g3ruh_muestras(const int16_t *x, int n);
int afsk12_ocupado(void);               /* está entrando una trama: desde sus banderas hasta un octavo de segundo después */
