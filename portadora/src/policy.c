/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que puede hacer el firmware de la portadora de calibración: lo del diagnóstico, y además una sola forma de
 * emitir: el BK4819 A con su PA interno al mínimo y la polarización del amplificador de la placa a cero, sin
 * micrófono ni modulación. El amplificador de potencia no se enciende nunca:
 *   0x36: solo 0x007F (apagado) o 0x0080 (PA del chip encendido, ganancia 0, polarización 0)
 *   0x30: lo de recepción, apagado o 0xC1FA (TX: VCO, PLL, PA del chip y DSP de TX; sin micrófono)
 *   0x33: lo de recepción, o una sola puerta de TX (VHF bit 3 o UHF bit 2), nunca las dos
 * Los pines del amplificador de HF, del selector 29/50 MHz y del micrófono siguen cerrados, como en el diagnóstico */
#include "policy.h"

uint32_t policy_blocked;

bool policy_pin(pin_t pin, bool high)
{
    switch (pin) {
    case P_HF_TX_PWR: case P_TX_2950: case P_MIC_SEL: return !high;
    case P_MODEM_TX: return high;
    default: return true;
    }
}

bool policy_bk(enum bk_chip chip, uint8_t reg, uint16_t val)
{
    if (chip == BK_B) {
        switch (reg) {
        case 0x30: case 0x33: return val == 0;
        case 0x36: return val == 0x007F;
        case 0x37: return val == 0x1D00;
        case 0x38: return true;
        default: return false;
        }
    }
    switch (reg) {
    case 0x30: return (val & 0x000E) == 0 || val == 0xC1FA;
    case 0x33: return (val & ~0x0033u) == 0 || val == 0x0008 || val == 0x0004;
    case 0x36: return val == 0x007F || val == 0x0080;
    case 0x00: return val == 0x8000 || val == 0;
    case 0x34: case 0x35: case 0x51: case 0x70: case 0x71:
        return val == 0;
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14:
    case 0x1E: case 0x1F: case 0x26: case 0x37: case 0x38: case 0x39:
    case 0x3E: case 0x43: case 0x47: case 0x48: case 0x49: case 0x7B:
        return true;
    default: return false;
    }
}

bool policy_cmx(uint8_t reg, uint16_t val)
{
    switch (reg) {
    case 0x01: return true;
    case 0xE0: return val == 0x1180 || val == 0x1100 || val == 0x1000;
    case 0xE1: return val == 0;
    case 0xE2: return true;
    default: return false;
    }
}

bool policy_nor(uint8_t cmd) { (void)cmd; return false; }      /* la flash no se toca */
