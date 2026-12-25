/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Qué se guarda y cuándo: los ajustes, a los 2 s del último cambio; los VFO y los mensajes, cuando llevan un rato quietos. */
#pragma once
#include "guarda.h"
#include "mando.h"
typedef struct { uint32_t vfo, msj; uint32_t vfo_visto, msj_visto; uint32_t ms, aj_ms, vfo_ms, msj_ms; uint8_t fallos, cerrada; } memoria_estado_t;
void memoria_arranca(memoria_estado_t *e, mando_t *m, const flash_t *f, const memoria_t *mem, int n_mem, uint32_t semilla);   /* en lugar de mando_inicio */
/* La flash no deja guardar: se avisa una vez, con el motivo, y no se intenta. */
void memoria_cierra(memoria_estado_t *e, mando_t *m, const char *motivo);
/* puede: 0 mientras se transmite o con la batería baja. Devuelve 1 si ha escrito. */
int memoria_tic(memoria_estado_t *e, mando_t *m, const flash_t *f, uint32_t ms, int puede);
