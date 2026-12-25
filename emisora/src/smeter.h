/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* S-meter IARU, igual que en la app: S9 = -73 dBm por debajo de 30 MHz y -93 desde ahí; 6 dB por unidad. */
#pragma once
#include <stdint.h>
#define S_SEGMENTOS 15          /* S1 a S9 y +10 a +60 dB */
typedef struct { uint8_t s, mas_db, segmentos; char texto[8]; } smeter_t;
smeter_t smeter_de(int dbm, uint32_t hz);
