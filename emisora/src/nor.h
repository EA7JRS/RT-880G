/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Flash externa de 4 MB (docs/drivers/07-flash-w25q32.md). Lee todo el chip; escribe y borra solo en nuestras dos zonas.
 * Del registro 1 solo se escribe su copia volátil (50 y 01), para proteger la calibración. No existen aquí las órdenes
 * que protegen zonas para siempre, tocan el registro 2 o el 3, o borran el chip. */
#pragma once
#include "guarda.h"

typedef struct {                /* lo que pone la placa */
	void (*cs)(int activo);
	uint8_t (*pasa)(uint8_t b);             /* un byte por el SPI */
	void (*espera_us)(uint32_t us);
} nor_bus_t;

typedef enum { NOR_BIEN, NOR_OCUPADA, NOR_AUSENTE, NOR_OTRO_TAMANO, NOR_NO_ESCRIBE, NOR_AJENA, NOR_SIN_PROTECCION } nor_estado_t;

/* Al encender. Solo con NOR_BIEN se puede guardar, y entonces la calibración queda protegida por el propio chip hasta
 * apagar (registro 1 = 0x68, volátil); NOR_SIN_PROTECCION: el chip no es Winbond o la protección no funciona. NOR_AJENA: en nuestra zona hay datos que no son nuestros y no se tocan.
 * puede: 0 con la batería baja; entonces una zona sin estrenar se queda como está y no se guarda hasta el próximo encendido. */
nor_estado_t nor_inicio(const nor_bus_t *bus, int puede);
/* La zona de datos (GU_DATOS), aparte: si está ocupada, solo se queda sin esos datos. Se llama al ir a cargarlos; para leerlos no hace falta. */
nor_estado_t nor_datos(int puede);
const char *nor_motivo(nor_estado_t e);          /* para memoria_cierra(); 0 si va bien */
uint32_t nor_id(void);
extern const flash_t nor;
