/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que llega por el cable (USART6), en un anillo que llena el DMA: la emisora no tiene interrupciones, y a 115200 Bd
 * un byte dura 87 µs, menos que una vuelta del programa. Con el anillo no se pierde ninguno mientras se lea cada 40 ms */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define CABLE_N 512u
void cable_inicio(void);
int cable_lee(void);            /* el siguiente byte; −1, no hay más */
