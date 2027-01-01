/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las tramas APRS oídas, una línea por el cable cada una: quién, cómo llegó y a qué distancia. Para las pruebas de
 * sensibilidad (tools/aprs_oidas.py las cuenta):
 *   aprs 144.800000 EA7XXX-9 fx25 clean dBm -95 km 23.4 via -
 * La línea sale OIDAS_TARDE_MS después de la trama: hasta que no acaba el bloque de FX.25 no se sabe que lo era. C puro */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define OIDAS_TARDE_MS 2500
#define OIDAS_N 2               /* hay poca RAM: con la tercera, la primera sale ya */
typedef struct { uint8_t de[7], via[7]; uint16_t ms, fcs, len; int16_t dbm; int32_t metros; } oida_t;  /* de y via, como en AX.25 (via a ceros: ninguno); metros: −1, no se sabe */
typedef struct { oida_t o[OIDAS_N]; uint8_t n; } oidas_t;
/* f: la trama AX.25 sin FCS. via: el último digipeater que la repitió; vacío, oída directa */
void oidas_nombre(const uint8_t *f, char o[10]);        /* siete bytes de AX.25 -> EA7XXX-9 */
bool oidas_lee(oida_t *o, const uint8_t *f, int len);
bool oidas_mete(oidas_t *q, const oida_t *o);           /* false: no cabe; antes, oidas_saca() con ya */
bool oidas_saca(oidas_t *q, uint32_t ms, bool ya, oida_t *o);    /* la que ya ha esperado bastante; con ya, la primera */
