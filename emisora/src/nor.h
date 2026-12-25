/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Flash externa de 4 MB (docs/drivers/07-flash-w25q32.md). Lee todo el chip; escribe y borra solo en nuestras dos zonas.
 * No existen aquí las órdenes que tocan registros, protegen zonas para siempre o borran el chip. */
#pragma once
#include "guarda.h"

typedef struct {                /* lo que pone la placa */
	void (*cs)(int activo);
	uint8_t (*pasa)(uint8_t b);             /* un byte por el SPI */
	void (*espera_us)(uint32_t us);
} nor_bus_t;

typedef enum { NOR_BIEN, NOR_OCUPADA, NOR_AUSENTE, NOR_OTRO_TAMANO, NOR_NO_ESCRIBE, NOR_AJENA } nor_estado_t;

/* Al encender. Solo con NOR_BIEN se puede guardar. NOR_AJENA: en nuestra zona hay datos que no son nuestros y no se tocan.
 * puede: 0 con la batería baja; entonces una zona sin estrenar se queda como está y no se guarda hasta el próximo encendido. */
nor_estado_t nor_inicio(const nor_bus_t *bus, int puede);
/* La zona de datos (GU_DATOS), aparte: si está ocupada, solo se queda sin esos datos. Se llama al ir a cargarlos; para leerlos no hace falta. */
nor_estado_t nor_datos(int puede);
const char *nor_motivo(nor_estado_t e);          /* para memoria_cierra(); 0 si va bien */
uint32_t nor_id(void);
extern const flash_t nor;
