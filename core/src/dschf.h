/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* LSD / DSC de onda media y corta (ITU-R M.493: F1B / J2B, 170 Hz de desplazamiento, 100 baudios), solo recepción, del
 * audio de BLU (USB) a 8 kHz. El tono alto es el estado B (0) y el bajo el Y (1) (M.493-15, 1.4); escucha a la vez con
 * los tonos al revés, para una grabación en LSB o un receptor que invierte: la llamada solo cuadra con la buena.
 * Las llamadas van a la misma lista que las del canal 70 (dsc_list, dsc_new) con dsc_inject(). El demodulador y el
 * montaje de los símbolos son los de dsc.c de WAVE-X+ (el canal 70), con los tiempos de 100 baudios. */
#pragma once
#include <stdint.h>

#define DSCHF_N 6
extern const uint32_t dschf_hz[DSCHF_N];       /* las frecuencias de socorro y seguridad de DSC, en Hz (la asignada) */
#define DSCHF_AUDIO 1700                        /* el centro de los dos tonos en el audio (M.493-15, 1.3.1) */
/* el dial en USB para escuchar f: f - 1700 Hz */
static inline uint32_t dschf_dial(uint32_t f) { return f - DSCHF_AUDIO; }

typedef struct { uint32_t llamadas, al_reves, malas; } dschf_stats_t;
extern dschf_stats_t dschf_stats;              /* las buenas de cada polaridad van una vez; malas: no cuadraron */

void dschf_inicio(int centro_hz);              /* centro de los tonos en el audio (DSCHF_AUDIO si se sintoniza f - 1700) */
void dschf_muestras(const int16_t *x, int n);  /* audio a 8000 muestras/s */
void dschf_segundo(uint32_t s);                /* el reloj, para no dar dos veces la misma llamada */
int dschf_ocupado(void);                       /* está leyendo una llamada */
