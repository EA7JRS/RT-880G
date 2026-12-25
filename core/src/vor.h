/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Radial de un VOR, a partir del audio de AM. Solo enteros.
 *
 * La emisora manda dos tonos de 30 Hz: el variable, en AM directa, y el de referencia, en FM (±480 Hz) sobre una
 * subportadora de 9960 Hz. El variable se retrasa respecto a la referencia tantos grados como el radial en que estás
 * (OACI, Anexo 10, vol. I). Un DVOR cambia quién lleva cada uno, pero se recibe igual.
 *
 * NECESITA AUDIO SIN FILTRAR a 24 000 muestras por segundo: de 30 Hz a 10,5 kHz. Con el audio de altavoz no hay radial.
 * SOLO COMO CURIOSIDAD: no sirve para navegar. */
#pragma once
#include <stdint.h>

#define VOR_FS 24000

typedef enum { VOR_NADA, VOR_SIN_30, VOR_SIN_9960, VOR_DUDOSO, VOR_BIEN } vor_estado_t;
typedef struct {
	int16_t radial10;       /* décimas de grado magnético, 0 a 3599, DESDE la emisora; -1 si no hay */
	uint8_t estado;         /* vor_estado_t */
	uint8_t calidad;        /* 0 a 100: cuánto se repite la medida */
	int16_t nivel30, nivel9960;     /* amplitud de cada tono en el audio; en una emisora van casi iguales */
	uint32_t n;             /* medidas hechas; cambia con cada una, 2 por segundo */
} vor_t;

extern vor_t vor;
void vor_inicio(void);
/* id: si no es 0, recibe la identificación (Morse a 1020 Hz) ya sin los demás tonos, a 8000 muestras por segundo y en
 * trozos de 40, para an_samples() con an_cw_pitch(1020). Sin separarla, el decodificador de CW no la oye. */
void vor_muestras(const int16_t *x, int n, void (*id)(const int16_t *x, int n));
/* La radio puede girar la fase de 30 Hz (condensadores, filtros). Se mide una vez en un sitio conocido y se resta. */
void vor_ajuste(int decimas);
int vor_al(void);               /* rumbo HACIA la emisora, en décimas; -1 si no hay */
