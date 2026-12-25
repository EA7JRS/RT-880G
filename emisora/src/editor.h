/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Escribir con el teclado numérico, a pulsaciones. '0' a '9'; '*' cambia Abc / abc / 123; '<' borra. */
#pragma once
#include <stdint.h>
enum { ED_MAYUS, ED_MINUS, ED_CIFRAS, N_ED };
typedef struct { char t[68]; uint8_t n, max, modo, vuelta; char ultima; uint16_t ms; } editor_t;
void editor_inicio(editor_t *e, int max, const char *texto);
void editor_tecla(editor_t *e, char k);
void editor_tic(editor_t *e, uint32_t ms);      /* pasado un segundo, la letra queda puesta */
const char *editor_letras(int cifra);
