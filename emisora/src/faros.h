/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Los VOR del mundo, en la flash externa: con la frecuencia y la identificación ya leída dan el nombre, la distancia y el
 * radial según el GPS. Sin ellos el VOR funciona igual. Los hace tools/navaids/vor_flash.py.
 *
 * Desde GU_DATOS + 4096: cabecera de 20 bytes («VORS», versión, cuántos, fecha AAAAMMDD, CRC-32 del resto, CRC-32 de la
 * cabecera), 201 índices de 16 bits (dónde empieza cada canal de 50 kHz desde 108,00) y 16 bytes por emisora, de menor a
 * mayor peso: identificación 15 bits, latitud 21, longitud 22 (diezmilésimas de grado, desde -90 y -180), declinación con que
 * está alineada 10 (décimas + 512; 1023 no se sabe) y nombre, 12 letras de 5 bits. */
#pragma once
#include "guarda.h"
typedef struct { char nombre[13]; uint8_t hay; int16_t decl10; int32_t lat, lon; } faro_t;     /* decl10: FARO_SIN si no se sabe */
#define FARO_SIN 32767
#define FARO_LEJOS 600000u      /* metros: más allá no se puede oír, y es otra */

int faros_inicio(const flash_t *f);             /* cuántos hay; 0 sin datos o dañados */
uint32_t faros_fecha(void);                     /* AAAAMMDD */
/* hay: se sabe dónde estamos (grados por 1e5). Si hay dos iguales, el más cercano */
int faros_busca(uint32_t hz, const char *id, int hay, int32_t la, int32_t lo, faro_t *q);
int faro_radial(const faro_t *q, int32_t la, int32_t lo, double anno);          /* décimas de grado, desde la emisora */

/* Cargar otros, a trozos y en orden. Hasta el último, los de antes ya no valen; la cabecera se escribe al final. */
int faros_carga(const flash_t *f, uint32_t desde, const void *b, uint32_t n, uint32_t total);    /* 1: bien; con el último trozo, además, comprobados */
