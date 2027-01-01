/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* MDC-1200 (docs/MDC1200.md): la ráfaga de identificación de los equipos profesionales, leída del audio del receptor a
 * 12 kHz: 10 muestras por bit. Cinco relojes de bit a la vez, desfasados dos muestras, buscan la sincronía; el que la
 * encuentra sigue los cambios de tono para no perder el paso si el reloj del otro va desviado. Vale la trama con el CRC bueno.
 * Lo recibido SE MUESTRA y nada más: ninguna orden de MDC-1200 hace nada en esta radio. C puro */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define MDC_HZ 12000
#define MDC_FASES 5
typedef struct { uint8_t orden, arg, estado; uint16_t unidad; } mdc_t;
typedef struct {
	int32_t pr[8], pi[8], sr, si;   /* el audio bajado de 1500 Hz a cero, y su suma de 8 muestras (un ciclo de 1500 Hz) */
	int32_t yr[10], yi[10];         /* esa suma, hace 1 a 10 muestras: un bit */
	uint8_t k8;
	uint8_t i, antes, sordo;        /* antes: el tono de la muestra anterior; sordo: muestras que faltan para admitir otra vez la misma trama */
	uint8_t ultima[6];
	struct { uint32_t alto, bajo; uint8_t suma, neg, n, falta, b[14]; } f[MDC_FASES];   /* alto y bajo: los últimos 40 bits; n: bits de datos que faltan; falta: muestras hasta el siguiente bit */
} mdc_rx_t;
void mdc_inicio(mdc_rx_t *r);
bool mdc_muestra(mdc_rx_t *r, int16_t x, mdc_t *o);     /* true: una trama entera y buena, una sola vez */
uint16_t mdc_crc(const uint8_t *b, int n);
void mdc_paridad(const uint8_t d[7], uint8_t p[7]);
void mdc_arma(const mdc_t *t, uint8_t b[14]);           /* los 14 bytes de una trama (pruebas, y emitir algún día) */
