/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que este firmware NO puede hacer. Todas las escrituras de pines y de
 * registros pasan por aquí; lo que no está permitido se descarta y se cuenta. */
#ifndef POLICY_H
#define POLICY_H
#include <stdbool.h>
#include <stdint.h>
#include "board.h"

enum bk_chip { BK_A = 0, BK_B = 1 };

bool policy_pin(pin_t pin, bool high);
bool policy_bk(enum bk_chip chip, uint8_t reg, uint16_t val);
bool policy_cmx(uint8_t reg, uint16_t val);
bool policy_nor(uint8_t cmd);

extern uint32_t policy_blocked; /* debe valer siempre 0 */
#endif
