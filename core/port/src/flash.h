/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo único que sats.c usa de la flash: leer la lista de satélites. La dirección es la de WAVE-X+ y aquí solo es un
 * nombre: quien ponga flash_read() la busca donde la guarde la RT-880G. */
#pragma once
#include <stdint.h>
#define FLASH_TLE 0xFB0000u
#define TLE_MAX (16u + 176u * 10u)      /* diez satélites, el formato «WXTL» del instalador */
int flash_read(uint32_t dir, void *b, uint32_t n);
