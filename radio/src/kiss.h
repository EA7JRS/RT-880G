/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* KISS por el cable (docs/KISS.md): la emisora como TNC para un programa del PC. Las tramas oídas salen como tramas de
 * datos del puerto 0; las que manda el PC se recogen enteras, con sus órdenes (TXDELAY, P, SlotTime, TXtail,
 * FullDuplex). Las tramas son AX.25 sin banderas ni FCS, como pide KISS (Chepponis y Karn, 1987). C puro */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define KISS_FEND 0xC0
#define KISS_FESC 0xDB
#define KISS_TFEND 0xDC
#define KISS_TFESC 0xDD
#define KISS_MAX 330            /* la trama AX.25 más larga que se acepta, como en WAVE-X+ */
typedef struct { uint8_t b[KISS_MAX + 1]; uint16_t n; uint8_t dentro, esc, larga; } kiss_rx_t;  /* b[0]: puerto y orden */
typedef struct { uint8_t txdelay, p, slot, cola, duplex; } kiss_par_t;  /* txdelay, slot y cola, en decenas de ms */
typedef enum { KISS_NADA, KISS_DATOS, KISS_ORDEN, KISS_MALA } kiss_que_t;

void kiss_saca(const uint8_t *f, int n, void (*pon)(uint8_t));  /* una trama de datos del puerto 0 */
int kiss_byte(kiss_rx_t *k, uint8_t c);         /* > 0: hay trama entera en k->b, de ese largo (con el byte de orden) */
void kiss_par_fabrica(kiss_par_t *p);           /* los de Dire Wolf: TXDELAY 300 ms, P 63, ranura 100 ms, cola 100 ms */
/* Qué es la trama de kiss_byte. KISS_DATOS: AX.25 en b + 1, de n − 1 bytes, con sus direcciones bien puestas.
 * KISS_ORDEN: un parámetro, ya guardado en p. KISS_MALA: datos que no son AX.25, o de otro puerto */
kiss_que_t kiss_mira(kiss_par_t *p, const uint8_t *b, int n);
