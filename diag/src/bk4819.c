/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* BK4819 por software, tres hilos. Toda escritura pasa por policy_bk().
 * Palabras de apagado y de recepción: fábrica 1.16 según el análisis de
 * uv98 rf-sequence (MIT, Copyright (c) 2026 YaziAranea and contributors). */
#include "drivers.h"
#include "hal.h"
#include "util.h"

static const struct { pin_t cs, sck, sda; } pins[2] = {
    [BK_A] = { P_BKA_CS, P_BKA_SCK, P_BKA_SDA },
    [BK_B] = { P_BKB_CS, P_BKB_SCK, P_BKB_SDA },
};

void bk_pins(void)
{
    for (unsigned c = 0; c < 2; c++) {
        pin_output(pins[c].cs, true, false);
        pin_output(pins[c].sck, false, false);
        pin_output(pins[c].sda, false, false);
    }
}

static void send(enum bk_chip c, uint32_t word, unsigned bits)
{
    while (bits--) {
        pin_write(pins[c].sck, false);
        pin_write(pins[c].sda, (word >> bits) & 1u);
        delay_us(1);
        pin_write(pins[c].sck, true);
        delay_us(1);
    }
    pin_write(pins[c].sck, false);
}

bool bk_write(enum bk_chip c, uint8_t reg, uint16_t val)
{
    if (!policy_bk(c, reg, val)) { policy_blocked++; return false; }
    pin_write(pins[c].sck, false);
    pin_write(pins[c].cs, false);
    send(c, ((uint32_t)reg << 16) | val, 24);
    pin_write(pins[c].cs, true);
    delay_us(1);
    return true;
}

uint16_t bk_read(enum bk_chip c, uint8_t reg)
{
    uint16_t v = 0;
    pin_write(pins[c].sck, false);
    pin_write(pins[c].cs, false);
    send(c, reg | 0x80u, 8);
    pin_input(pins[c].sda, PULL_NONE);
    delay_us(1);
    for (int i = 0; i < 16; i++) {
        pin_write(pins[c].sck, true);
        v = (uint16_t)((v << 1) | (pin_read(pins[c].sda) ? 1 : 0));
        delay_us(1);
        pin_write(pins[c].sck, false);
        delay_us(1);
    }
    pin_write(pins[c].cs, true);
    pin_output(pins[c].sda, false, false);
    delay_us(1);
    return v;
}

bool bk_off(enum bk_chip c)
{
    static const struct { uint8_t reg; uint16_t val; } off[] = {
        { 0x33, 0x0000 }, { 0x36, 0x007F }, { 0x30, 0x0000 }, { 0x37, 0x1D00 },
    };
    bool ok = true;
    for (unsigned i = 0; i < 4; i++) bk_write(c, off[i].reg, off[i].val);
    for (unsigned i = 0; i < 4; i++) ok &= bk_read(c, off[i].reg) == off[i].val;
    return ok;
}

bool bk_present(enum bk_chip c)
{
    const uint16_t old = bk_read(c, 0x38);
    bool ok = true;
    bk_write(c, 0x38, 0xA55A); ok &= bk_read(c, 0x38) == 0xA55A;
    bk_write(c, 0x38, 0x5AA5); ok &= bk_read(c, 0x38) == 0x5AA5;
    bk_write(c, 0x38, old);
    return ok;
}

/* 0x2B: el bit 10 quita el paso alto de 300 Hz de recepción, el 9 el paso bajo de 3 kHz y el 8 el desénfasis. Para el
 * APRS: la placa ya tiene su propio desénfasis camino de PA5 (docs/drivers/10), y con el del chip van dos */
bool bk_audio_plano(bool plano)
{
    const uint16_t v = plano ? 0xC700 : 0xC000;
    return bk_write(BK_A, 0x2B, v) && bk_read(BK_A, 0x2B) == v;
}

bool bk_ganancia(uint16_t r13) { return bk_write(BK_A, 0x13, r13); }

bool bk_receta(uint16_t r43, uint16_t r47, uint16_t r48, uint16_t r7e, uint16_t r2b, uint16_t r3d, bool afc)
{
    bk_write(BK_A, 0x47, 0x6040);           /* callado mientras se cambia */
    bk_write(BK_A, 0x3D, r3d);
    bk_write(BK_A, 0x73, (uint16_t)((bk_read(BK_A, 0x73) & ~0x10u) | (afc ? 0u : 0x10u)));
    bk_write(BK_A, 0x43, r43);
    bk_write(BK_A, 0x48, r48);
    bk_write(BK_A, 0x7E, r7e);
    bk_write(BK_A, 0x2B, r2b);
    bk_ganancia(0x03FF);
    bk_write(BK_A, 0x47, r47);
    return bk_read(BK_A, 0x47) == r47 && bk_read(BK_A, 0x48) == r48 && bk_read(BK_A, 0x3D) == r3d;
}

static uint16_t lin_puesto[3], lin_leido[3];     /* 0x47, 0x43 y 0x7E de la última bk_lineal() */
/* de_fabrica (solo AM): como la 1.16, que en AM no escribe 0x7E ni 0x2B. La ganancia automática del chip sigue en marcha
 * (0x302E, el valor del arranque) por debajo de la del programa, que solo mueve 0x13; el audio, con el desénfasis de la FM;
 * y el AFC, encendido */
bool bk_lineal(uint16_t r43, uint16_t r47, bool fi_cero, bool de_fabrica)
{
    const uint16_t r7e = de_fabrica ? 0x302E : 0xB02E;
    bk_write(BK_A, 0x47, 0x6040);           /* callado mientras se cambia */
    if (fi_cero) {
        bk_write(BK_A, 0x3D, 0);
        bk_write(BK_A, 0x73, (uint16_t)(bk_read(BK_A, 0x73) | 0x10u));      /* AFC apagado: perseguiría la portadora y el tono se iría */
    }
    if (de_fabrica && !fi_cero) bk_write(BK_A, 0x73, (uint16_t)(bk_read(BK_A, 0x73) & ~0x10u));
    bk_write(BK_A, 0x43, r43);
    bk_write(BK_A, 0x7E, r7e);              /* 0xB02E: ganancia fija en el escalón de 0x13, que lleva el programa */
    bk_ganancia(0x03FF);
    if (!de_fabrica) bk_write(BK_A, 0x2B, 0xC100);  /* sin desénfasis: es de la FM, y la placa ya quita agudos (docs/drivers/10) */
    bk_write(BK_A, 0x47, r47);
    /* Lo escrito, releído. Hasta el 2027-01-01, si algo no cuadraba se apagaba el receptor, y en la radio la AM no recibía:
     * **0x7E no devuelve lo escrito** (medido ese día: se escribe 0xB02E y se lee 0xB7EE; los bits 10 a 6 vuelven a 1). De
     * 0x7E solo se comparan los que mandan: 15 a 12 (ganancia fija y su índice) y 5 a 0 (filtros de continua). Y ya no se
     * apaga por esto: basta con que el chip siga recibiendo; lo que no cuadre va a la traza (bk_lineal_leido) */
    lin_puesto[0] = r47; lin_puesto[1] = r43; lin_puesto[2] = r7e;
    lin_leido[0] = bk_read(BK_A, 0x47); lin_leido[1] = bk_read(BK_A, 0x43); lin_leido[2] = bk_read(BK_A, 0x7E);
    return bk_read(BK_A, 0x30) == 0xBFF1;
}
bool bk_lineal_leido(uint16_t puesto[3], uint16_t leido[3])
{
    bool igual = true;
    for (int i = 0; i < 3; i++) { puesto[i] = lin_puesto[i]; leido[i] = lin_leido[i]; igual = igual && !((lin_puesto[i] ^ lin_leido[i]) & (i == 2 ? 0xF03Fu : 0xFFFFu)); }
    return igual;
}

/* Ya recibiendo, otra frecuencia por la misma ruta: el sintetizador se calibra al volver a poner 0x30, como WAVE-X+. Sin
 * reiniciar el chip ni esperar: al afinar banda lateral o telegrafía no se oye un corte en cada paso */
bool bk_afina(uint32_t hz)
{
    uint16_t route;
    bool relay;
    if (!rx_route(hz, &route, &relay) || bk_read(BK_A, 0x30) != 0xBFF1 || bk_read(BK_A, 0x33) != route) return false;
    const uint32_t f = (hz + 5u) / 10u;
    bk_write(BK_A, 0x38, (uint16_t)f);
    bk_write(BK_A, 0x39, (uint16_t)(f >> 16));
    bk_write(BK_A, 0x30, 0x0200);
    bk_write(BK_A, 0x30, 0xBFF1);
    return bk_read(BK_A, 0x30) == 0xBFF1 && bk_read(BK_A, 0x38) == (uint16_t)f;
}

bool bk_receive(uint32_t hz)
{
    static const struct { uint8_t reg; uint16_t val; } init[] = {
        { 0x37, 0x1D0F },
        { 0x13, 0x03BE }, { 0x12, 0x037B }, { 0x11, 0x027B }, { 0x10, 0x007A },
        { 0x14, 0x0019 }, { 0x49, 0x2A38 }, { 0x7B, 0x8420 },
        { 0x34, 0 }, { 0x35, 0 },
        { 0x1E, 0x4C58 }, { 0x1F, 0xA656 }, { 0x3E, 0xA037 }, { 0x26, 0x13A0 },
        { 0x70, 0 }, { 0x71, 0 }, { 0x51, 0 },
        { 0x43, 0x3028 },               /* 25 kHz */
        { 0x48, 0xB3A8 },               /* nivel de audio fijo */
        { 0x47, 0x6140 },               /* audio FM */
        { 0x2B, 0xC000 },               /* con los filtros y el desénfasis de recepción del chip */
    };
    uint16_t route;
    bool relay;
    if (!rx_route(hz, &route, &relay)) return false;
    if (!bk_off(BK_A)) return false;

    bk_write(BK_A, 0x00, 0x8000);
    delay_ms(10);
    bk_write(BK_A, 0x00, 0);
    if (!bk_off(BK_A)) return false;    /* el reset del chip no puede dejar nada abierto */

    for (unsigned i = 0; i < sizeof init / sizeof init[0]; i++)
        bk_write(BK_A, init[i].reg, init[i].val);

    const uint32_t f = (hz + 5u) / 10u;
    bk_write(BK_A, 0x38, (uint16_t)f);
    bk_write(BK_A, 0x39, (uint16_t)(f >> 16));
    bk_write(BK_A, 0x37, 0x1F0F);
    delay_ms(10);
    bk_write(BK_A, 0x30, 0x0200);
    bk_write(BK_A, 0x30, 0xBFF1);       /* recepción: PA, micro y DSP de TX a 0 */
    pin_write(P_ANT_RELAY, relay);
    bk_write(BK_A, 0x33, route);
    delay_ms(20);
    if (bk_read(BK_A, 0x30) != 0xBFF1 || bk_read(BK_A, 0x33) != route ||
        bk_read(BK_A, 0x36) != 0x007F || bk_read(BK_A, 0x38) != (uint16_t)f) {
        bk_off(BK_A);
        return false;
    }
    return true;
}
