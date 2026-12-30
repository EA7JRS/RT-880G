/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
bool reloj_120mhz(void);         /* false: sigue a 8 MHz, como el arranque */
/* HICKTRIM (CRM_CTRL[7:2], 0,25 % por paso): mueve el HICK «pasos» y devuelve el valor nuevo, o −1 si saldría de
 * ±12 pasos (±3 %) del de fábrica, que se toma la primera vez. */
int reloj_retoca(int pasos);
int reloj_trim(void);
