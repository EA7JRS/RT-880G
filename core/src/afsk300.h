/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* APRS de onda corta a 300 bd: tonos de 1600 y 1800 Hz (200 Hz de salto) en banda lateral superior, con el audio a
 * 8000 muestras por segundo (26,67 por bit). Solo recibe, y solo AX.25 (ni FX.25 ni IL2P).
 *
 * Sale de afsk.c de WAVE-X+ (commit d38c600), que lo retiró en su 2.1.22: aquí sigue haciendo falta. Los correladores
 * son los de WaveX. Cambia lo que fallaba con ruido de fondo, que en onda corta lo hay siempre: el corte entre los dos
 * tonos va a media altura entre el pico y el valle (con la media de cada lado, en las banderas se colaba un bit de más);
 * el reloj de bit corrige de cada cambio de tono la dieciseisava parte de su error, y no la cuarta (se saltaba bits); y
 * cada bit pasa a ax25.c con lo seguro que fue, para que el arreglo de bits solo pruebe los dudosos.
 * Aguanta la emisora 40 Hz fuera de frecuencia y el reloj de audio un 1 % rápido o lento. Prueba: core/test/afsk300.c */
#pragma once
#include <stdint.h>

typedef void (*afsk300_fn)(const uint8_t *trama, int len, int corregida);      /* AX.25 sin FCS; corregida: no llegó limpia */
void afsk300_inicio(afsk300_fn cb);
void afsk300_muestras(const int16_t *x, int n);
int afsk300_ocupado(void);              /* está entrando una trama: desde sus banderas hasta 150 ms después */
