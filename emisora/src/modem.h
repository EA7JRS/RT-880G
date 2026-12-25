/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El módem del modo APRS. El de 1200 es el CMX868; los otros dos los demodula el procesador con los decodificadores del
 * DM-32 (WAVE-X+), y por ahora solo reciben:
 *   FSK 4800    2FSK, el APRS FSK de los trackers APRS LoRa+ a 4,8 kbps. Pide el audio del discriminador sin filtros de
 *               voz, a 24 000 muestras por segundo
 *   HF 300 bd   AFSK de 1600 y 1800 Hz en banda lateral, por el receptor de onda corta. Audio a 8000 muestras por segundo
 * En onda corta no hay otro APRS que el de 300 bd: por debajo de 28 MHz se escucha así, diga lo que diga el ajuste. */
#pragma once
#include <stdint.h>
#include "escucha.h"

enum { MODEM_1200, MODEM_4800, MODEM_OFF, N_MODEM };            /* el ajuste */
typedef enum { MD_NADA, MD_AFSK1200, MD_FSK4800, MD_HF300 } modem_t;     /* el que toca en una frecuencia */
modem_t modem_de(int ajuste, uint32_t hz);
const char *modem_nombre(modem_t m);
int modem_emite(modem_t m);             /* 1: con este se puede emitir (solo el de 1200) */

/* El audio de lo sintonizado, cuando mando_sintonia() pide DEC_APRS300 o DEC_APRS48. Con otro decodificador, no hace nada. */
void modem_audio(dec_t dec, const int16_t *x, int n);
int modem_saca(uint8_t *f, int max);    /* una trama recibida (AX.25 sin FCS) y su largo; 0, no hay */
int modem_ocupado(void);                /* está entrando una trama */
void modem_reinicia(void);
typedef struct { uint32_t tramas, corregidas, perdidas; } modem_cuenta_t;        /* perdidas: llegaron con la cola llena */
extern modem_cuenta_t modem_cuenta;
