/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Flash externa W25Q32, SPI modo 0 por software. SOLO LECTURA: no existe aquí
 * ninguna orden de escritura ni de borrado, y policy_nor() tampoco la dejaría pasar. */
#include "drivers.h"
#include "hal.h"
#include "util.h"

void nor_pins(void)
{
    pin_output(P_NOR_CS, true, false);
    pin_output(P_NOR_SCK, false, false);
    pin_output(P_NOR_DI, false, false);
    pin_input(P_NOR_DO, PULL_UP);
}

static uint8_t xfer(uint8_t out)
{
    uint8_t in = 0;
    for (int i = 7; i >= 0; i--) {
        pin_write(P_NOR_DI, (out >> i) & 1);
        pin_write(P_NOR_SCK, true);
        in = (uint8_t)((in << 1) | (pin_read(P_NOR_DO) ? 1 : 0));
        pin_write(P_NOR_SCK, false);
    }
    return in;
}

static bool command(uint8_t cmd)
{
    if (!policy_nor(cmd)) { policy_blocked++; return false; }
    pin_write(P_NOR_CS, false);
    xfer(cmd);
    return true;
}

static uint32_t jedec(void)
{
    uint32_t id = 0;
    if (!command(0x9F)) return 0;
    for (int i = 0; i < 3; i++) id = id << 8 | xfer(0);
    pin_write(P_NOR_CS, true);
    return id;
}

uint32_t nor_id(void)
{
    uint32_t id = jedec();
    if (id == 0 || id == 0xFFFFFF) {    /* quizá dormida: despertar y repetir */
        command(0xAB);
        pin_write(P_NOR_CS, true);
        delay_us(50);
        id = jedec();
    }
    return id;
}

uint32_t nor_status(void)
{
    static const uint8_t cmd[3] = { 0x05, 0x35, 0x15 };
    uint32_t v = 0;
    for (int i = 0; i < 3; i++) {
        if (!command(cmd[i])) return 0;
        v = v << 8 | xfer(0);
        pin_write(P_NOR_CS, true);
        delay_us(1);
    }
    return v;
}

bool nor_security_blank(uint32_t *crc)
{
    bool blank = true;
    *crc = 0;
    for (uint8_t r = 0x10; r <= 0x30; r = (uint8_t)(r + 0x10)) {
        if (!command(0x48)) return false;
        xfer(0); xfer(r); xfer(0); xfer(0);    /* dirección y un byte de relleno */
        for (int i = 0; i < 1024; i++) {
            const uint8_t b = xfer(0);
            blank &= b == 0xFF;
            *crc = crc32_update(*crc, &b, 1);
        }
        pin_write(P_NOR_CS, true);
        delay_us(1);
    }
    return blank;
}

bool nor_read(uint32_t addr, uint8_t *buf, unsigned n)
{
    if (addr >= 0x400000u || n > 0x400000u - addr) return false;
    if (!command(0x05)) return false;
    const uint8_t busy = xfer(0) & 1u;
    pin_write(P_NOR_CS, true);
    if (busy) return false;
    if (!command(0x03)) return false;
    xfer((uint8_t)(addr >> 16)); xfer((uint8_t)(addr >> 8)); xfer((uint8_t)addr);
    while (n--) *buf++ = xfer(0);
    pin_write(P_NOR_CS, true);
    return true;
}
