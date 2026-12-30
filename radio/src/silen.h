/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El silenciador de FM de la emisora: la misma lógica que el de WAVE-X+ (src/rf.c rf_poll), con los umbrales medidos
 * en la RT-880G. C puro, sin la placa: lo prueba radio/test/test_silen.c en el PC. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
	bool abierto;
	int16_t pico;           /* nivel mientras está abierto, con su pico bajando 3 dB por lectura */
	uint16_t cola_ms;       /* tiempo con el ruido por encima del umbral estando abierto */
	uint16_t suelo_t;       /* lecturas desde la última vez que bajó el suelo */
	int16_t suelo[66];      /* nivel de canal vacío por tramo de 10 MHz (0 a 650 MHz); 0 = aún sin leer */
} silen_t;

/* Una lectura (cada SILEN_MS): sq 0 a 9 (0 abierto), la frecuencia, el nivel en dBm y la lectura de ruido del BK4819
 * (registro 0x65). Devuelve si se oye */
#define SILEN_MS 20
bool silen_lee(silen_t *s, int sq, uint32_t hz, int dbm, int ruido);
int silen_umbral(int sq);                   /* el ruido por debajo del que abre */
int silen_suelo(const silen_t *s, uint32_t hz);
