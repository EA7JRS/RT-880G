/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Reposo de la pantalla: cuándo dormirla y despertarla, con los 120 ms de la hoja del ST7789VW. */
#include <stdio.h>
#include "../src/reposo.h"

static int n, fallos;
#define V(c) do { n++; if (!(c)) { fallos++; printf("FALLA línea %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
	reposo_t r = { 0 };
	V(reposo_paso(&r, true, 0) == REPOSO_NADA);              /* despierta al arrancar */
	V(reposo_paso(&r, false, 50) == REPOSO_NADA);            /* menos de 120 ms desde el arranque */
	V(reposo_paso(&r, false, 119) == REPOSO_NADA);
	V(reposo_paso(&r, false, 120) == REPOSO_DORMIR);
	V(r.dormida);
	V(reposo_paso(&r, false, 5000) == REPOSO_NADA);          /* una sola orden */
	V(reposo_paso(&r, true, 6000) == REPOSO_DESPERTAR);
	V(reposo_paso(&r, true, 6010) == REPOSO_NADA);
	V(reposo_paso(&r, false, 6100) == REPOSO_NADA);          /* luz apagada en seguida: espera a los 120 ms */
	V(reposo_paso(&r, true, 6110) == REPOSO_NADA);           /* y si vuelve antes, no hubo reposo */
	V(reposo_paso(&r, false, 6119) == REPOSO_NADA);
	V(reposo_paso(&r, false, 6120) == REPOSO_DORMIR);        /* 120 ms desde el SLPOUT de las 6000 */
	r.desde = 0xFFFFFFC0u; r.dormida = false;                /* vuelta del contador */
	V(reposo_paso(&r, false, 0x10u) == REPOSO_NADA);         /* 80 ms */
	V(reposo_paso(&r, false, 0x40u) == REPOSO_DORMIR);       /* 128 ms */
	printf("reposo de la pantalla: %d comprobaciones, %d fallos\n", n, fallos);
	return fallos != 0;
}
