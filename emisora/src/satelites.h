/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La lista de satélites guardada en la flash, para sats.c de WAVE-X+: hasta diez, en el mismo formato «WXTL» de su instalador. */
#pragma once
#include "guarda.h"
#include "sats.h"
void satelites_inicio(const flash_t *f);                        /* lee la guardada */
int satelites_guarda(const flash_t *f, const void *lista, int n);       /* 1: comprobada, guardada y en uso */
