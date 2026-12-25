/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Graves y agudos para el altavoz, a 8 kHz y solo con enteros: dos estantes de primer orden, con el codo de los graves
 * en 250 Hz y el de los agudos en 2 kHz. Bajar deshace justo lo que hace subir. En plano no toca ni una muestra, y lo
 * que no cabe se recorta, no da la vuelta. No pasa por aquí nada de lo que va a un decodificador. */
#pragma once
#include <stdint.h>
typedef struct { int32_t b0, b1, a1, x1, y1; } ecual_tramo_t;  /* b0 a 0: plano */
typedef struct { ecual_tramo_t g, a; } ecual_t;
void ecual_pon(ecual_t *e, int graves_db, int agudos_db);       /* de -12 a +12 dB, de 3 en 3; lo demás, al paso más cercano */
void ecual(ecual_t *e, int16_t *x, int n);                      /* en el sitio */
