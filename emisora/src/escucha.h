/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Qué se escucha. Hay un solo receptor de VHF y UHF: la guardia son vistazos cortos mientras lo principal está callado.
 * Lleva la cuenta de cuánto se ha escuchado de verdad, para que la pantalla no prometa lo que no hace. */
#pragma once
#include <stdint.h>
typedef enum { DEC_NADA, DEC_DSC, DEC_406, DEC_SAME, DEC_121, DEC_VOR, DEC_APRS300, DEC_APRS48, DEC_APRS96, DEC_APRS12, DEC_DSCHF, DEC_ACARS } dec_t;       /* DEC_APRS*: modem.h; DEC_DSCHF: dschf.h (DSC de onda media y corta, en USB) */
/* modo: modo_t; mudo: el altavoz no debe sonar */
/* busca: radio comercial, buscar la emisora siguiente hacia arriba (1) o hacia abajo (-1) desde hz, y decir dónde con mando_emisora() */
typedef struct { uint32_t hz; uint8_t modo, dec, mudo, libre;   /* libre: era de SCOPE; se queda para no mover las listas de valores */ int8_t busca; } sintonia_t;
enum { GU_16, GU_DSC, GU_406, GU_SAME, N_GUARDIAS };
typedef enum { GE_OFF, GE_GUARDIA, GE_OYENDO, GE_OCUPADO, GE_PANTALLA } guardia_estado_t;
typedef struct {
	uint8_t mira, dentro;           /* guardia que tiene el receptor, + 1; 0 lo principal */
	uint8_t turno, solo, ocupado, mascara;
	uint32_t t, seco[N_GUARDIAS];
	uint32_t same_ms, elige_ms;
	int16_t same_dbm[7]; uint8_t same_canal, midiendo;
	uint32_t vent_ms, en_ms[N_GUARDIAS]; uint8_t pct[N_GUARDIAS], hay_pct;   /* % del último rato escuchándolo */
	uint32_t s, ult_s[N_GUARDIAS]; uint16_t ms;     /* última señal oída; 0 nunca */
} escucha_t;
extern const sintonia_t gu_sint[N_GUARDIAS];
extern const uint32_t noaa_hz[7];
/* base: lo principal. solo: una pantalla tiene el receptor para ella y la guardia espera. abierto: hay señal en lo que se
 * está escuchando ahora mismo. leyendo: algún decodificador está recibiendo algo. dbm: de lo que se escucha ahora mismo. */
sintonia_t escucha_tic(escucha_t *e, const sintonia_t *base, int solo, int mascara, uint32_t ms, int abierto, int leyendo, int dbm);
guardia_estado_t escucha_estado(const escucha_t *e, int g);
