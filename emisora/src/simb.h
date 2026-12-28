/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Los símbolos APRS, en la flash externa (desde GU_SIMB) y no en el firmware: 25 KB menos en la flash del AT32. Los hace
 * tools/gen_simbolos.py y los carga el instalador, como los VOR. Sin ellos la pantalla pone el código del símbolo en un cuadro.
 *
 * Cabecera de 20 bytes («SIMB», versión 1, cuántos, 0 (4), CRC-32 del resto, CRC-32 de la cabecera), la clave de cada uno
 * (tabla: 0 primaria, 1 alternativa; y código), y luego cada uno en 336 bytes: 16 colores RGB565 (el bajo primero),
 * 16 transparencias y 24 × 24 puntos de 4 bits, el par en un byte (el de la izquierda abajo). */
#pragma once
#include "guarda.h"
#define SIM_LADO 24
#define SIMB_MAX 192
typedef struct { uint16_t c[16]; uint8_t a[16]; uint8_t px[SIM_LADO * SIM_LADO / 2]; } simbolo_t;      /* 16 colores con transparencia */
int simb_inicio(const flash_t *f);              /* cuántos hay; 0 sin datos o dañados */
int simb_cuantos(void);
uint32_t simb_crc(void);
int simb_busca(int tabla, int codigo);          /* el número, o -1 */
int simb_lee(int i, simbolo_t *s);              /* 1: en s */
int simb_parte(const flash_t *f, int sector, int p, const uint8_t *b);     /* cargarlos: como faros_parte (carga.h) */
