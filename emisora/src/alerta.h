/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La cola de alertas: socorro DSC, baliza 406, tono de 121,5, emergencia APRS y SAME. Una por causa; la más grave, delante. */
#pragma once
#include <stdint.h>
enum { AL_DSC, AL_406, AL_121, AL_APRS, AL_SAME, AL_FAV, AL_RNG, AL_VA };
enum { NV_AVISO = 1, NV_URGENCIA, NV_SOCORRO };         /* cian, ámbar, rojo */
#define N_ALERTAS 4
#define ALERTA_CALLA_S 600u                     /* cerrada, la misma no vuelve en 10 minutos, salvo que empeore */
typedef struct {
	uint8_t tipo, nivel, hay_pos;
	uint16_t canal;                         /* marino en el que escuchar; 0 ninguno */
	char clave[16];                         /* de quién es: hexid, MMSI o indicativo */
	char titulo[24], que[32], quien[36];
	int32_t lat, lon;
	uint32_t s; uint16_t veces;
} alerta_t;
typedef struct {
	alerta_t a[N_ALERTAS]; uint8_t n;
	struct { char clave[16]; uint8_t tipo, nivel; uint32_t s; } callada[6];
	uint16_t suena_ms, vista_ms;            /* lleva sonando; lleva delante la primera */
	uint8_t muda;
} alertas_t;
int alerta_pon(alertas_t *q, const alerta_t *a);        /* 1 si es nueva y hay que avisar */
void alerta_cierra(alertas_t *q, uint32_t ahora_s);     /* la de delante */
void alerta_tic(alertas_t *q, uint32_t ms);
uint16_t alerta_tono(const alertas_t *q);               /* Hz que han de sonar ahora; 0 silencio */
