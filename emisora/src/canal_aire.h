/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Canales de la banda aérea (AIC 10/23 de ENAIRE; tabla de la CAP 1573 de la CAA). Cada 25 kHz caben cuatro números de
 * canal: el acabado en .000 es de 25 kHz y su número es la frecuencia; .005, .010 y .015 son de 8,33 kHz y su número NO lo
 * es: 118.005 emite en 118,0000, 118.010 en 118,0083 y 118.015 en 118,0167.
 * El VFO, las memorias y la pantalla llevan el número de canal; la frecuencia de verdad se pone al sintonizar (lineal.c) */
#pragma once
#include <stdint.h>
#define PASO_833 8330u          /* como paso del VFO: no son hercios, es «el canal siguiente» */
static inline int aire_banda(uint32_t hz) { return hz >= 118000000u && hz < 137000000u; }
static inline int aire_833(uint32_t hz) { const uint32_t r = hz % 25000u; return aire_banda(hz) && (r == 5000u || r == 10000u || r == 15000u); }
static inline uint32_t aire_hz(uint32_t hz)
{
	if (!aire_833(hz)) return hz;
	const uint32_t r = hz % 25000u;
	return hz - r + (r == 5000u ? 0u : r == 10000u ? 8333u : 16667u);
}
/* El canal siguiente o anterior, de 25 o de 8,33 kHz; en los bordes de la banda da la vuelta */
static inline uint32_t aire_canal(uint32_t hz, int pasos)
{
	const int32_t n = (137000000 - 118000000) / 25000 * 4;
	const uint32_t d = hz - 118000000u, r = d % 25000u, s = r / 5000u > 3u ? 3u : r / 5000u;
	int32_t k = (int32_t)(d / 25000u * 4u + s);
	if (pasos < 0 && r != s * 5000u) k++;   /* entre dos canales: el de abajo es el primero que se pasa */
	k = ((k + pasos) % n + n) % n;
	return 118000000u + (uint32_t)(k / 4) * 25000u + (uint32_t)(k % 4) * 5000u;
}
