/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* SI4732 por I2C a unos 100 kHz, por software y con límite en cada espera.
 * Orden 01 1F 05: identificador de biblioteca; el chip se apaga solo después. */
#include "drivers.h"
#include "hal.h"

#define ADDR 0x11u

static void scl(bool v) { pin_write(P_SI_SCL, v); delay_us(5); }
static void sda(bool v) { pin_write(P_SI_SDA, v); delay_us(2); }

static bool scl_high(void)              /* admite que el chip alargue el reloj */
{
    scl(true);
    for (int i = 0; i < 200; i++) { if (pin_read(P_SI_SCL)) return true; delay_us(5); }
    return false;
}

static void start(void) { sda(true); scl(true); sda(false); delay_us(5); scl(false); }
static void stop(void)  { sda(false); scl(true); sda(true); delay_us(5); }

static bool wr(uint8_t b)
{
    for (int i = 7; i >= 0; i--) { sda((b >> i) & 1); if (!scl_high()) return false; scl(false); }
    sda(true);
    if (!scl_high()) return false;
    const bool ack = !pin_read(P_SI_SDA);
    scl(false);
    return ack;
}

static uint8_t rd(bool ack)
{
    uint8_t b = 0;
    sda(true);
    for (int i = 0; i < 8; i++) {
        scl_high();
        b = (uint8_t)((b << 1) | (pin_read(P_SI_SDA) ? 1 : 0));
        scl(false);
    }
    sda(!ack);
    scl(true);
    scl(false);
    sda(true);
    return b;
}

static bool read_n(uint8_t *buf, unsigned n)
{
    start();
    if (!wr((uint8_t)(ADDR << 1 | 1u))) { stop(); return false; }
    for (unsigned i = 0; i < n; i++) buf[i] = rd(i + 1 < n);
    stop();
    return true;
}

static enum si_result probe(uint8_t reply[8])
{
    static const uint8_t cmd[3] = { 0x01, 0x1F, 0x05 };
    if (!pin_read(P_SI_SCL) || !pin_read(P_SI_SDA)) return SI_BUS_STUCK;
    start();
    bool ok = wr((uint8_t)(ADDR << 1));
    for (unsigned i = 0; ok && i < 3; i++) ok = wr(cmd[i]);
    stop();
    if (!ok) return SI_NO_ACK;
    for (int i = 0; i < 100; i++) {     /* 1 s como mucho */
        delay_ms(10);
        if (!read_n(reply, 1)) continue;
        if (reply[0] & 0x80) {
            if (reply[0] & 0x40) return SI_ERROR;
            return read_n(reply, 8) ? SI_OK : SI_TIMEOUT;
        }
    }
    return SI_TIMEOUT;
}

enum si_result si_probe(uint8_t reply[8])
{
    for (int i = 0; i < 8; i++) reply[i] = 0;
    pin_output(P_SI_PWR, true, false);
    delay_ms(100);
    pin_output(P_SI_SCL, true, true);
    pin_output(P_SI_SDA, true, true);
    delay_ms(1);
    const enum si_result r = probe(reply);
    pin_input(P_SI_SCL, PULL_NONE);     /* no alimentar el chip por el bus */
    pin_input(P_SI_SDA, PULL_NONE);
    pin_write(P_SI_PWR, false);
    return r;
}
