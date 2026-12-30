/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El audio del receptor en el procesador: PA5 (la salida de audio del BK4819, ficha 10) a 12 000 muestras por segundo,
 * sin gastar procesador: el temporizador TMR3 dispara el ADC1 y el DMA1 deja cada muestra en un anillo. El bucle va
 * sacando lo que ha llegado (audio_lee) para el decodificador de APRS. Las otras entradas del ADC (laterales, batería)
 * van por el grupo «preempt», que se cuela entre dos muestras sin pararlas (audio_canal). */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define AUDIO_HZ 12000
#define AUDIO_N 512                     /* el anillo: 43 ms; el bucle lo vacía en cada vuelta y entre las bandas de pantalla */
bool audio_inicio(uint32_t hclk_mhz);   /* tras adc_init(); false: el ADC no arranca así (se sigue sin audio) */
int audio_lee(int16_t *x, int max);     /* las muestras nuevas, sin continua y a escala de 16 bits; si se pasó, las más nuevas */
int audio_canal(unsigned canal);        /* una lectura de otro canal del ADC (0-4095), sin parar el audio; −1 si falla */
uint32_t audio_perdidas(void);          /* veces que el anillo dio la vuelta sin vaciarse */
