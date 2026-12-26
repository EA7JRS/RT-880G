/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El módem del modo APRS. El de 1200 lo leen a la vez el CMX868 y el procesador, con el demodulador de señal débil
 * (afsk12.h: audio del discriminador a 12 000 muestras por segundo, plano o con desénfasis); la trama que sacan los dos
 * entra una vez. Los demás los hace el procesador con los decodificadores del DM-32 (WAVE-X+):
 *   FSK 4800    2FSK, el APRS FSK de los trackers APRS LoRa+ a 4,8 kbps y del DM-32. Desviación de 1,2 kHz
 *   FSK 9600    lo mismo al doble: el G3RUH de 9600 de siempre (el perfil FSK de fábrica de los trackers). Desviación
 *               de 3 kHz y canal de 25 kHz: solo de 400 MHz arriba; por debajo se queda en AFSK 1200
 *   HF 300 bd   AFSK de 1600 y 1800 Hz en banda lateral, por el receptor de onda corta. Solo recibe. Audio a 8000/s
 * Los dos FSK van con cinco muestras por bit: a 24 000 por segundo el de 4800 y a 48 000 el de 9600, en recepción (el
 * audio del discriminador sin filtros de voz) y en emisión (al modulador, sin pasar por el camino del micrófono).
 * En onda corta no hay otro APRS que el de 300 bd: por debajo de 28 MHz se escucha así, diga lo que diga el ajuste. */
#pragma once
#include <stdint.h>
#include "escucha.h"

enum { MODEM_1200, MODEM_4800, MODEM_9600, MODEM_OFF, N_MODEM };        /* el ajuste */
typedef enum { MD_NADA, MD_AFSK1200, MD_FSK4800, MD_HF300, MD_FSK9600 } modem_t;         /* el que toca en una frecuencia */
modem_t modem_de(int ajuste, uint32_t hz);
const char *modem_nombre(modem_t m);
int modem_emite(modem_t m);             /* 1: con este se puede emitir (todos menos el de onda corta) */
uint32_t modem_ancho_hz(modem_t m);     /* lo que ocupa en el aire; 0: el del canal de FM (AFSK 1200) */

/* Emisión. La trama que da mando_tic() (AX.25 sin FCS) sale con la corrección de errores del ajuste APRS > FEC (FEC_* de
 * ax25.h: AX.25 a secas, FX.25 con 16, 32 o 64 bytes de control, o IL2P+CRC), igual que en el DM-32 y en los trackers.
 * Una trama que no cabe en FX.25 o en IL2P sale como AX.25. En recepción se leen todas, sin elegir.
 *   AFSK 1200: los bits para el CMX868 los da ax25_tx_bits() con ese mismo FEC.
 *   FSK: modem_tx_pon() prepara la trama y modem_tx_muestras() va sacando la señal para el modulador, con filtro
 *        gaussiano (BT 0,5), a modem_tx_hz() muestras por segundo. MODEM_TX_PICO es la desviación nominal,
 *        modem_tx_desvio(). Antes y después de la trama, el centro (cero). */
#define MODEM_TX_PICO 16384
int modem_tx_pon(modem_t m, const uint8_t *f, int len, int fec);       /* 0: ese módem no emite así, o la trama no cabe */
int modem_tx_muestras(int16_t *x, int max);     /* cuántas ha puesto; 0: se acabó */
int modem_tx_bits(const uint8_t **bits);        /* la línea de la trama puesta, un bit por símbolo, el primero arriba (para las pruebas) */
uint32_t modem_tx_hz(modem_t m);                /* 24 000 o 48 000; 0 si no emite así */
uint32_t modem_tx_desvio(modem_t m);            /* Hz */

/* El audio de lo sintonizado, cuando mando_sintonia() pide DEC_APRS12, DEC_APRS300, DEC_APRS48 o DEC_APRS96. Con otro
 * decodificador, no hace nada. En DEC_APRS12 prueba además, a trozos, los bits dudosos de las tramas que no cuadraron:
 * como mucho, lo que cuesta leer 33 bits por muestra que entra */
void modem_audio(dec_t dec, const int16_t *x, int n);
int modem_saca(uint8_t *f, int max);    /* una trama recibida (AX.25 sin FCS) y su largo; 0, no hay */
int modem_ocupado(void);                /* está entrando una trama */
void modem_reinicia(void);
typedef struct { uint32_t tramas, corregidas, perdidas; } modem_cuenta_t;        /* perdidas: llegaron con la cola llena */
#define MODEM_DOBLE_MS 2500u     /* la misma trama por el CMX868 y por el procesador, con esto de diferencia como mucho, es una */
extern modem_cuenta_t modem_cuenta;
