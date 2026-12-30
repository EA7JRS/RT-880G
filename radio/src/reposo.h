/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Reposo de la pantalla con la luz apagada (hoja del ST7789VW 1.0, SLPIN 10h y SLPOUT 11h): en reposo se paran su
 * convertidor DC/DC, su oscilador y el barrido del panel, y la memoria guarda la imagen. Menos ruido hacia el receptor y
 * menos consumo. Restricciones de la hoja: 120 ms entre un SLPOUT y el SLPIN siguiente; 5 ms tras cada uno antes de otra
 * orden (eso lo cumple placa.c). Aquí solo se decide cuándo; sin hardware, para probarlo en el PC. */
#ifndef REPOSO_H
#define REPOSO_H
#include <stdbool.h>
#include <stdint.h>

enum { REPOSO_NADA, REPOSO_DORMIR, REPOSO_DESPERTAR };
#define REPOSO_MIN_DESPIERTA_MS 120u

typedef struct { bool dormida; uint32_t desde; } reposo_t;

/* luz: la quiere encendida la emisora. ahora: milisegundos desde el arranque. */
static inline int reposo_paso(reposo_t *r, bool luz, uint32_t ahora)
{
	if (luz) {
		if (!r->dormida) return REPOSO_NADA;
		r->dormida = false; r->desde = ahora;
		return REPOSO_DESPERTAR;
	}
	if (r->dormida || ahora - r->desde < REPOSO_MIN_DESPIERTA_MS) return REPOSO_NADA;
	r->dormida = true;
	return REPOSO_DORMIR;
}
#endif
