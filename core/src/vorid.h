/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La identificación en Morse de un VOR o un ILS. No es un decodificador de CW: aprovecha lo que la norma fija (OACI,
 * Anexo 10): tono de 1020 Hz ±50, unas 7 palabras por minuto, dos a cuatro letras, y repetida siempre igual al menos
 * cada diez segundos. Lee cada pasada suelta y, además, superpone las repeticiones para sacarla del ruido.
 * Solo enteros. Entra el audio a 8000 muestras por segundo, plano o de altavoz. */
#pragma once
#include <stdint.h>
typedef enum { VID_NADA, VID_LEIDO, VID_SEGURO } vorid_estado_t;        /* LEIDO: una vez; SEGURO: la misma dos veces o más */
typedef struct {
	char id[5];
	uint8_t estado, veces, ppm;     /* veces leída igual; palabras por minuto */
	int8_t desvio;                  /* Hz del tono respecto a 1020 */
	uint8_t hace_s;                 /* desde la última lectura; 255 mucho */
	uint32_t n;                     /* cambia con cada lectura */
} vorid_t;
extern vorid_t vorid;
void vorid_inicio(void);                                /* al cambiar de emisora */
void vorid_muestras(const int16_t *x, int n);
