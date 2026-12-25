/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* De "qué teclas están apretadas" a "qué ha hecho el usuario": sin rebotes, con pulsación larga y repetición iguales en
 * toda la interfaz. La PTT no pasa por aquí: su camino es otro y más corto. */
#pragma once
#include <stdint.h>
enum { T_0, T_1, T_2, T_3, T_4, T_5, T_6, T_7, T_8, T_9, T_AST, T_ALM, T_OK, T_SUBE, T_BAJA, T_ATRAS, T_LAT1, T_LAT2, T_ALARMA, N_TECLAS };
typedef enum {
	G_NADA,
	G_CORTA,        /* al soltar, si no llegó a larga */
	G_LARGA,        /* a los 600 ms, sin esperar a soltar */
	G_PASO,         /* solo subir y bajar: al apretar, y luego repetida, cada vez más deprisa */
} gesto_t;
typedef struct { uint8_t tecla; uint8_t gesto; } pulsa_t;
typedef struct { uint32_t cruda, firme; uint16_t quieta_ms, dura_ms, prox_ms; int8_t tecla; uint8_t larga; } teclas_t;
void teclas_inicio(teclas_t *t);
/* apretadas: un bit por tecla. Llamar cada pocos ms. Con dos a la vez no se da ninguna hasta soltarlas. */
pulsa_t teclas_lee(teclas_t *t, uint32_t apretadas, uint32_t ms);
