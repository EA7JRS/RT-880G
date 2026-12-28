/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El cable con el instalador web (instalador/). Las tramas son las de WAVE-X+: AB CD, orden, largo (2, el bajo primero), datos y
 * la suma de la orden a los datos; se contesta con la orden + 0x80. Solo hay cuatro órdenes, y ninguna emite ni toca ajustes,
 * mensajes o calibración:
 *   I  quién es: texto de 24, versión del cable, estado de la zona de ajustes y de la de datos (nor_estado_t), satélites,
 *      VOR (2), símbolos (2), fecha AAAAMMDD (4), CRC de los VOR (4), identificador de la flash (4), CRC de los símbolos (4):
 *      48 bytes
 *   v  un trozo de los VOR: sector (2), parte 0 a 3 y 1024 bytes; el sector 0, el último (faros_parte)
 *   s  un trozo de los símbolos APRS, igual (simb_parte)
 *   u  los satélites: la lista «WXTL» entera (satelites_guarda)
 * Las tres últimas contestan un byte, enl_t. Lo que llega mal no se contesta: el ordenador lo repite. */
#pragma once
#include <stdint.h>
#include "nor.h"
typedef enum { ENL_MAL, ENL_BIEN, ENL_AJENA, ENL_BATERIA } enl_t;
typedef struct {
	const char *version;                    /* hasta 23 letras */
	void (*envia)(const uint8_t *b, int n);
	int (*bateria)(void);                   /* 1: hay para borrar y escribir */
} enlace_placa_t;
void enlace_inicio(const enlace_placa_t *p, nor_estado_t ajustes);     /* después de nor_inicio, faros_inicio, simb_inicio y satelites_inicio */
void enlace_byte(uint8_t c);            /* no desde la interrupción: escribe en la flash antes de contestar */
void enlace_tic(uint32_t ms);           /* deja caer una trama a medias */
const char *enlace_nota(void);          /* lo que se está cargando, para la pantalla; 0 si nada */
