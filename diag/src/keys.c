/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "drivers.h"
#include "hal.h"

static const pin_t cols[4] = { P_COL0, P_COL1, P_COL2, P_COL3 };
static const pin_t rows[4] = { P_ROW0, P_ROW1, P_ROW2, P_ROW3 };

void keys_pins(void)
{
    /* drenador abierto: dos teclas a la vez no cortocircuitan columnas */
    for (int i = 0; i < 4; i++) { pin_output(cols[i], true, true); pin_input(rows[i], PULL_UP); }
    pin_input(P_PTT, PULL_UP);
}

uint16_t keys_scan(void)
{
    uint16_t m = 0;
    for (unsigned c = 0; c < 4; c++) {
        pin_write(cols[c], false);
        delay_us(20);
        for (unsigned r = 0; r < 4; r++) if (!pin_read(rows[r])) m |= (uint16_t)(1u << (c * 4 + r));
        pin_write(cols[c], true);
        delay_us(20);
    }
    return m;
}

const char *key_name(unsigned bit)
{
    static const char *const n[16] = {
        "1", "4", "7", "*", "2", "5", "8", "0", "3", "6", "9", "#",
        "MENU", "ARRIBA", "ABAJO", "EXIT",
    };
    return bit < 16 ? n[bit] : "?";
}
