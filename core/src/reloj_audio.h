/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Corrige el reloj de muestreo del audio antes de los decodificadores.
 *
 * El MCU de la RT-880G no tiene cristal: su oscilador se va hasta un ±2,5 %, y varios
 * decodificadores no aguantan ni un 0,5 %. Con el error medido contra el GPS, esto devuelve
 * el audio a 8000 muestras por segundo exactas. Solo enteros; interpolación cúbica. */
#pragma once
#include <stdint.h>

#define RELOJ_AUDIO_MAX_PPM 40000       /* ±4 %: más que el peor caso del oscilador */

typedef void (*reloj_audio_salida)(const int16_t *x, int n);

typedef struct {
    int32_t h[4];
    uint32_t fase, paso;                /* Q24: posición y avance, en muestras de entrada */
} reloj_audio_t;

/* error_ppm: cuánto corre de más el reloj del MCU (positivo: salen muestras de más). */
void reloj_audio_inicio(reloj_audio_t *r, int32_t error_ppm);
/* Cambia la corrección sin cortar el audio. */
void reloj_audio_ajustar(reloj_audio_t *r, int32_t error_ppm);
void reloj_audio_muestras(reloj_audio_t *r, const int16_t *x, int n, reloj_audio_salida salida);
