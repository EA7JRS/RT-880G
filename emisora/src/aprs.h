/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* APRS entero: lo que entra va a estaciones y mensajes; lo que sale, por orden: acuses, mensajes y baliza. */
#pragma once
#include "baliza.h"
#include "estaciones.h"
#include "mensajes.h"

typedef struct {
	baliza_t bcn;
	est_t est;
	msj_t msj;
	char yo[10];
	uint32_t s; uint16_t ms;        /* reloj desde el encendido */
	uint32_t pausa_ms, azar;
	uint8_t bcn_pide, bcn_mano;     /* le toca; pedida con la tecla BCN */
	int16_t que;                    /* lo último entregado para transmitir */
	uint32_t tramas;                /* oídas */
	char repetida_por[10]; uint32_t repetida_s;     /* quién repitió la última nuestra */
	char nueva[10];                 /* EA7JRS: estación (o objeto) oída por primera vez en la última trama; "" ninguna (para la tarjeta emergente) */
} aprs_t;

enum { APRS_NADA, APRS_ESTACION, APRS_MENSAJE, APRS_EMERGENCIA };

void aprs_inicio(aprs_t *a, const bcn_cfg_t *cfg, uint32_t semilla);
int aprs_oida(aprs_t *a, const uint8_t *f, int len);    /* AX.25 sin FCS; APRS_*: qué avisar */
/* Llamar a menudo. Si hay algo que transmitir, la trama y su largo; luego, aprs_salio() o aprs_ocupado(). */
int aprs_tic(aprs_t *a, uint32_t ms, int tx_abierta, uint8_t *out, int max);
void aprs_salio(aprs_t *a);
void aprs_ocupado(aprs_t *a);           /* canal ocupado: otra vez entre 1 y 5 s después */
void aprs_config(aprs_t *a, const bcn_cfg_t *cfg);
bcn_espera_t aprs_baliza_ya(aprs_t *a, int tx_abierta);  /* tecla BCN: BCN_LISTA si sale, o por qué no */
int aprs_mensaje(aprs_t *a, const char *para, const char *texto);
