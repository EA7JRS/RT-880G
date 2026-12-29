/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Radio FM comercial con el SI4732 (radio/src/si_fm.c). Solo recepción. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Que se oiga hz (64-108 MHz); busca: 0, o ±1 para buscar la siguiente emisora. false: fuera de banda o el chip no contesta */
bool si_fm_pon(uint32_t hz, int busca);
/* Cada vuelta del bucle. Al acabar una búsqueda: la emisora en Hz, o 1 si no hay ninguna; si no, 0 */
uint32_t si_fm_tic(uint32_t ms);
bool si_fm_oye(void);                   /* sintonizado y oyendo */
bool si_fm_fallo(void);                 /* el chip no contesta */
bool si_fm_nivel(int *dbm, int *snr);
void si_fm_apaga(void);
