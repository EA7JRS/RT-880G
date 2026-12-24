/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* CMX868 por C-BUS (docs/drivers/05). Solo identificación; nunca modo TX. */
#include "drivers.h"
#include "hal.h"

static void put(uint32_t v, unsigned bits)
{
    while (bits--) {
        pin_write(P_CMX_CLK, false);
        pin_write(P_CMX_TXD, (v >> bits) & 1u);
        delay_us(1);
        pin_write(P_CMX_CLK, true);
        delay_us(1);
    }
}

static bool cmx_write(uint8_t reg, uint16_t val)
{
    if (!policy_cmx(reg, val)) { policy_blocked++; return false; }
    pin_write(P_CMX_CS, false);
    delay_us(1);
    put(reg, 8);
    if (reg != 0x01) put(val, 16);
    pin_write(P_CMX_CS, true);
    delay_us(2);
    return true;
}

static uint16_t cmx_status(enum pull pull)
{
    uint16_t v = 0;
    pin_input(P_CMX_RXD, pull);
    pin_write(P_CMX_CS, false);
    delay_us(1);
    put(0xE6, 8);
    for (int i = 0; i < 16; i++) {
        pin_write(P_CMX_CLK, false);
        delay_us(2);
        v = (uint16_t)((v << 1) | (pin_read(P_CMX_RXD) ? 1 : 0));
        pin_write(P_CMX_CLK, true);
        delay_us(1);
    }
    pin_write(P_CMX_CS, true);
    delay_us(2);
    return v;
}

enum cmx_result cmx_probe(uint16_t *status)
{
    *status = 0xFFFF;
    /* PB4 alto = otro módem: sus líneas no se tocan. */
    if (pin_read(P_MODEM_SEL)) return CMX_OTHER_MODEM;

    pin_output(P_CMX_CS, true, false);
    pin_output(P_CMX_CLK, true, false);
    pin_output(P_CMX_TXD, false, false);
    delay_ms(10);
    cmx_write(0x01, 0);
    delay_ms(50);
    cmx_write(0xE0, 0x1180);            /* encendido, en reset, cristal de 11,0592 MHz */
    delay_ms(25);
    cmx_write(0xE0, 0x1100);
    cmx_write(0xE1, 0);
    cmx_write(0xE2, 0x303E);            /* RX Bell 202 */
    delay_ms(100);

    /* Un chip presente manda sobre las resistencias internas; una línea al aire, no. */
    const uint16_t up = cmx_status(PULL_UP), down = cmx_status(PULL_DOWN);
    cmx_write(0xE2, 0);
    cmx_write(0xE0, 0x1000);
    pin_input(P_CMX_RXD, PULL_DOWN);
    *status = up;
    if (up == 0xFFFF && down == 0x0000) return CMX_ABSENT;
    /* bits de energía, dato y salida directa cambian solos: no cuentan */
    if ((up ^ down) & 0xF000u) return CMX_BUS;
    if (up == 0xFFFF) return CMX_BUS;
    return CMX_OK;
}
