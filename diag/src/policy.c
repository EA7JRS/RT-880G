/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "policy.h"

uint32_t policy_blocked;

bool policy_pin(pin_t pin, bool high)
{
    switch (pin) {
    case P_HF_TX_PWR:            /* alimentación del amplificador de HF */
    case P_TX_2950:              /* selector de TX 29/50 MHz */
    case P_MIC_SEL:              /* entrada de micrófono */
        return !high;
    case P_MODEM_TX:             /* el audio del módem nunca va al transmisor */
        return high;
    default:
        return true;
    }
}

bool policy_bk(enum bk_chip chip, uint8_t reg, uint16_t val)
{
    if (chip == BK_B) {          /* el segundo chip solo se identifica y se duerme */
        switch (reg) {
        case 0x30: case 0x33: return val == 0;
        case 0x36: return val == 0x007F;
        case 0x37: return val == 0x1D00;
        case 0x38: return true;
        default: return false;
        }
    }
    switch (reg) {
    case 0x30: return (val & 0x000E) == 0;     /* ganancia PA, micrófono y DSP de TX */
    case 0x33: return (val & ~0x0033u) == 0;   /* bits 3 y 2: alimentación TX V y U */
    case 0x36: return val == 0x007F;           /* PA deshabilitado y a cero */
    case 0x2B: return (val & ~0x0700u) == 0xC000u;     /* filtros de audio: solo los de recepción (bits 10 a 8) */
    case 0x3D: return val == 0 || val == 0x2AAB;       /* frecuencia intermedia: cero o la de fábrica */
    case 0x7E: return (val & 0x0FFF) == 0x002E;        /* solo la ganancia de recepción, fija o automática */
    case 0x73: return true;                            /* AFC: solo recepción */
    case 0x00: return val == 0x8000 || val == 0;
    case 0x34: case 0x35: case 0x51: case 0x70: case 0x71:
        return val == 0;                       /* GPIO simples; sin tonos */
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
    case 0x01: return true;                    /* reset */
    case 0xE0: return val == 0x1180 || val == 0x1100 || val == 0x1000;
    case 0xE1: return val == 0;                /* modo TX: solo apagado */
    case 0xE2: return true;                    /* modo RX */
    default: return false;                     /* $E3 (dato TX) y $E8, nunca */
    }
}

bool policy_nor(uint8_t cmd)
{
    switch (cmd) {
    case 0x03:                                 /* leer */
    case 0x05: case 0x35: case 0x15:           /* leer los tres registros de estado */
    case 0x48:                                 /* leer los registros de seguridad */
    case 0x9F: case 0xAB:                      /* identificar y despertar */
        return true;
    default: return false;                     /* ni borrar ni escribir */
    }
}
