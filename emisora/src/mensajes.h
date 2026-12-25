/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Mensajes APRS: acuses, reintentos y repetidos, con las reglas de la app y de WAVE-X+.
 *   cinco envíos, con 30 s, 1, 2 y 5 min entre ellos, y 15 min más por si el acuse llega tarde
 *   a un grupo o boletín, una sola vez y sin acuse
 *   todo mensaje con número se confirma, también repetido: el primer acuse pudo perderse */
#pragma once
#include <stdint.h>
#include "aprs_fmt.h"

#define N_MSJ 24
#define MSJ_LARGO 67
#define MSJ_ENVIOS 5
typedef enum {
	MSJ_RECIBIDO, MSJ_DE_GRUPO,
	MSJ_ESPERA,             /* nuestro, aún no ha salido */
	MSJ_ENVIADO,            /* ha salido y falta el acuse */
	MSJ_CONFIRMADO, MSJ_SIN_ACUSE, MSJ_RECHAZADO, MSJ_A_GRUPO, MSJ_PARADO,
} msj_estado_t;
typedef struct {
	char con[10];           /* con quién es la conversación: una estación o un grupo */
	char autor[10];         /* en un grupo, quién lo dice */
	char texto[MSJ_LARGO + 1], id[6];
	uint16_t serie;         /* su nombre: el sitio en la lista cambia */
	uint8_t estado, envios, leido;
	uint8_t h, m;           /* UTC; h 255 si no había hora */
	uint8_t viejo;          /* de antes de encender: su edad no se sabe */
	uint32_t s, prox_s;     /* cuándo (desde el encendido); el siguiente envío */
} mensaje_t;
typedef struct {
	mensaje_t m[N_MSJ];     /* el más antiguo, primero */
	uint8_t n, numero;
	uint16_t serie;
	struct { char a[10], id[6]; uint16_t serie; uint32_t s; } acuse[4];
	uint8_t n_acuse;
} msj_t;

int msj_repasa(msj_t *t);                       /* lo leído de la flash: 0 si está mal. Lo que esperaba salir o acuse, ya no se envía */
void msj_inicio(msj_t *t, uint32_t semilla);
/* yo: "EA7JRS-7". 1 si hay un mensaje nuevo que enseñar. h 255: sin hora. */
int msj_recibe(msj_t *t, const char *yo, const aprs_pkt_t *p, uint32_t ahora_s, int h, int m);
/* 0 si no vale: destino mal escrito, texto vacío, largo o con caracteres que APRS no admite. */
int msj_escribe(msj_t *t, const char *yo, const char *a, const char *texto, uint32_t ahora_s, int h, int m);
int msj_destino_vale(const char *a, const char *yo);     /* un indicativo o un grupo, y no uno mismo */
int msj_texto_vale(const char *texto);
void msj_para(msj_t *t, int i);                 /* no lo intenta más */
int msj_otra_vez(msj_t *t, int i, uint32_t ahora_s);    /* uno sin acuse, desde el principio y con otro número */
void msj_borra(msj_t *t, const char *con);      /* toda la conversación; lo que faltara por enviar, tampoco sale */
void msj_leido(msj_t *t, const char *con);
int msj_sin_leer(const msj_t *t, const char *con);      /* con 0: todos */
int msj_charlas(const msj_t *t, uint8_t idx[N_MSJ]);    /* el último de cada conversación, el más reciente primero */
void msj_tic(msj_t *t, uint32_t ahora_s);               /* da por perdidos los agotados */
/* El siguiente que toca enviar: su campo de información. que: a quién avisar luego con msj_hecho. 0 nada. */
int msj_sale(const msj_t *t, uint32_t ahora_s, char *info, int max, int *que);
void msj_hecho(msj_t *t, int que, uint32_t ahora_s);
