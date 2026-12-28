/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Cargar un archivo desde el ordenador en una zona de la flash externa (los VOR, los símbolos): sectores de 4096 (el archivo,
 * relleno con FF) en cuatro partes de 1024, de la 0 a la 3. El sector 0 va el último porque lleva la cabecera (20 bytes), y la
 * cabecera se escribe lo último de todo: si se corta a medias, lo que hay no vale y se repite. */
#pragma once
#include "guarda.h"
#define CARGA_CAB 20u
typedef struct {
	uint32_t dir, fin;                      /* la zona */
	int (*cabecera)(const uint8_t *c);      /* 1: la de este archivo, con su suma */
	int (*inicio)(const flash_t *f);        /* al acabar: lo comprueba y lo pone en uso; 0 si no vale */
	void (*olvida)(void);                   /* desde la primera parte, lo de antes ya no vale */
	uint8_t cab[CARGA_CAB], sector, p;      /* sector: el de la última parte buena, más 1 */
	uint32_t crc;
} carga_t;
/* 1: bien; con la última, además, comprobado */
int carga_parte(const flash_t *f, carga_t *c, int sector, int p, const uint8_t *b);
