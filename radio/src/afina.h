/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El HICK afinado con el GPS. Sin cristal, el reloj de la radio es el oscilador RC interno: ±2 % de −40 a 85 °C (hoja de
 * datos 2.03 del AT32F423), y con él el audio de 12 kHz de PA5, el puerto serie y los tiempos de la telegrafía. El GPS
 * manda su ráfaga de NMEA cada segundo de su reloj, de unos ppm: contando los ciclos entre ráfagas durante un minuto se
 * sabe el error del HICK, y HICKTRIM (CRM_CTRL[7:2], 20 kHz por paso = 0,25 %, a más, más rápido; manual de
 * referencia 2.04, §22) lo corrige. Queda dentro de ±0,13 %. No hace falta que el GPS tenga posición.
 * Aquí, sin hardware, para probarlo en el PC: solo cuenta y decide. */
#ifndef AFINA_H
#define AFINA_H
#include <stdint.h>

#define AFINA_VENTANA_S 60u        /* segundos por medida */
#define AFINA_PASO_PPM 2500        /* lo que mueve un paso de HICKTRIM */
#define AFINA_MARGEN_PPM 1500      /* por debajo, no se toca: el siguiente paso no lo mejoraría */
#define AFINA_MAX_PASOS 8          /* por medida */
#define AFINA_HUECO_MS 100u        /* sin bytes del GPS durante esto, el '$' siguiente empieza ráfaga */

typedef struct {
	uint64_t ciclos;           /* ciclos de la medida (60 s a 120 MHz no caben en 32 bits) */
	uint32_t ultima;           /* ciclos de la última ráfaga */
	uint32_t segundos;         /* segundos del GPS entre las dos */
	int32_t error_ppm;         /* el de la última medida, para el cable */
	uint8_t midiendo;
	uint8_t medidas;           /* cuenta las medidas acabadas, haya o no que corregir */
} afina_t;

/* Una ráfaga del GPS que empieza en «ahora» (ciclos), con «por_s» ciclos nominales por segundo. Devuelve los pasos de
 * HICKTRIM que hay que sumar (negativo: el reloj va rápido), o 0. */
static inline int afina_rafaga(afina_t *a, uint32_t ahora, uint32_t por_s)
{
	if (!a->midiendo) { a->midiendo = 1; a->ultima = ahora; a->segundos = 0; a->ciclos = 0; return 0; }
	const uint32_t dt = ahora - a->ultima;
	const uint32_t n = (dt + por_s / 2u) / por_s;                  /* segundos que han pasado, por si faltó alguna ráfaga */
	const uint32_t lejos = dt > n * por_s ? dt - n * por_s : n * por_s - dt;
	if (n < 1u || n > 3u || lejos > por_s / 20u) {                 /* más de un 5 %: no es una ráfaga de segundo; se empieza otra vez */
		a->ultima = ahora; a->segundos = 0; a->ciclos = 0;
		return 0;
	}
	a->ultima = ahora; a->segundos += n; a->ciclos += dt;
	if (a->segundos < AFINA_VENTANA_S) return 0;
	const uint64_t esperado = (uint64_t)a->segundos * por_s;
	const int64_t de_mas = (int64_t)a->ciclos - (int64_t)esperado;
	a->error_ppm = (int32_t)(de_mas * 1000000 / (int64_t)esperado);
	a->segundos = 0; a->ciclos = 0; a->medidas++;
	const int32_t e = a->error_ppm;
	if (e > -AFINA_MARGEN_PPM && e < AFINA_MARGEN_PPM) return 0;
	int pasos = (int)((e > 0 ? e + AFINA_PASO_PPM / 2 : e - AFINA_PASO_PPM / 2) / AFINA_PASO_PPM);
	if (pasos > AFINA_MAX_PASOS) pasos = AFINA_MAX_PASOS;
	if (pasos < -AFINA_MAX_PASOS) pasos = -AFINA_MAX_PASOS;
	a->midiendo = 0;                                               /* tras el cambio, una medida nueva desde cero */
	return -pasos;
}
#endif
