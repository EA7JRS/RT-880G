/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Guardar en la flash externa sin perder lo anterior si se va la corriente a medias (docs/drivers/07-flash-w25q32.md).
 * Cada cosa tiene un anillo de sectores: el registro nuevo se escribe en el hueco siguiente y el viejo no se toca hasta
 * que el nuevo está entero y releído. Con esto, además, el desgaste se reparte. */
#pragma once
#include <stdint.h>

#define GU_BASE 0x3E0000u       /* nuestra zona: los últimos 128 KB. Fuera de ella no se escribe nunca */
#define GU_FIN  0x400000u
#define GU_SECTOR 4096u
#define GU_DATOS 0x0E0000u      /* otros 128 KB para datos que se cargan desde el ordenador (faros.h). En una radio real la
                                 * fábrica tiene sus voces hasta 0x3DCFFF y no escribe aquí (docs/drivers/07-flash-w25q32.md) */
#define GU_DATOS_FIN (GU_DATOS + 0x20000u)
#define GU_VOR_FIN (GU_DATOS + 0x10000u)    /* los VOR, desde el segundo sector (el primero, la marca); luego los símbolos APRS */
#define GU_SIMB GU_VOR_FIN

typedef struct {                /* el driver de la flash; todas devuelven 1 si ha ido bien */
	int (*lee)(uint32_t dir, void *b, uint32_t n);
	int (*escribe)(uint32_t dir, const void *b, uint32_t n);        /* dentro de una página de 256 */
	int (*borra)(uint32_t dir);                                     /* un sector de 4 KB */
} flash_t;

typedef struct { uint32_t base; uint8_t sectores, tipo, version; uint16_t hueco; } anillo_t;     /* hueco: bytes por registro, múltiplo de 256 y divisor de 4096 */
extern const anillo_t gu_ajustes, gu_vfo, gu_mensajes, gu_satelites;

#define GU_CABECERA 20
uint32_t guarda_crc(uint32_t c, const void *b, uint32_t n);     /* CRC-32, el de siempre; se empieza con 0 */
int guarda_lee(const flash_t *f, const anillo_t *a, void *b, int n);    /* 1: b tiene el último bueno, y mide n */
/* Dónde está el último bueno, para leerlo a trozos sin gastar RAM; 0 si no hay. n: lo que mide */
uint32_t guarda_donde(const flash_t *f, const anillo_t *a, int *n);
int guarda_pon(const flash_t *f, const anillo_t *a, const void *b, int n);      /* 1: escrito y releído */
