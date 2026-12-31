/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Los dos VFO, las memorias y la entrada de frecuencia por teclado. Sin nada de la placa. */
#pragma once
#include <stdint.h>
#include "bandas.h"

typedef struct {
	uint32_t hz;
	int32_t desplaza;       /* TX = hz + desplaza */
	uint16_t tono;          /* CTCSS en décimas de Hz, 0 ninguno */
	uint8_t modo;
	uint8_t estrecho;       /* FM de 12,5 kHz */
	uint32_t paso : 18;     /* Hz; el de FM, AM y demás */
	uint32_t fino : 14;     /* el de banda lateral y telegrafía, en decenas de Hz; 0, el de fábrica (así lo guardado antes vale) */
} canal_t;
#define PASO_FINO 100u
typedef struct { char nombre[12]; canal_t c; } memoria_t;

typedef struct {
	canal_t c;
	uint8_t mr;             /* 1: memorias */
	uint16_t mem;
	canal_t vfo;            /* lo que había al pasar a memorias */
	canal_t por_banda[24];  /* lo último de cada banda (hz 0: aún sin usar) */
} lado_t;

typedef struct { lado_t l[2]; uint8_t activo; } vfo_guardado_t;         /* lo que se recuerda al apagar */
typedef struct {
	lado_t l[2];
	uint8_t activo;         /* 0 A, 1 B */
	const memoria_t *mem; uint16_t n_mem;
	char tecleo[10]; uint8_t n_tecleo;      /* la frecuencia a medio escribir */
} vfo_t;

void vfo_inicio(vfo_t *v, const memoria_t *mem, uint16_t n);
void vfo_a_guardar(const vfo_t *v, vfo_guardado_t *g);
void vfo_recupera(vfo_t *v, const vfo_guardado_t *g);    /* solo lo que siga siendo válido */
canal_t *vfo_ahora(vfo_t *v);
int vfo_poner(vfo_t *v, uint32_t hz);           /* 0: no la recibe nadie, no cambia nada */
void vfo_girar(vfo_t *v, int pasos);            /* un paso (VFO) o una memoria (MR) */
int vfo_fino(const canal_t *c);                 /* 1: LSB, USB y CW, que llevan su propio paso */
uint32_t vfo_paso(const canal_t *c);            /* el del modo en que está */
void vfo_paso_poner(canal_t *c, uint32_t hz);
void vfo_banda(vfo_t *v, int dir);
void vfo_modo(vfo_t *v, int dir);
int vfo_modo_poner(vfo_t *v, modo_t m);
void vfo_mr(vfo_t *v);
void vfo_cambiar(vfo_t *v);                     /* A / B */
/* Teclado: '0' a '9', '.', '<' borra, 'E' acepta, 'X' cancela. Seis cifras seguidas bastan (145500 = 145,500 MHz).
 * Devuelve 1 si ha cambiado la frecuencia, -1 si lo escrito no vale, 0 si sigue. */
int vfo_tecla(vfo_t *v, char t);
nav_t nav_de(const canal_t *c);                 /* con el canal en AM */
uint32_t vfo_tx_hz(const canal_t *c);
uint32_t vfo_ancho(const canal_t *c);           /* Hz que ocupa al transmitir */
void vfo_texto(uint32_t hz, char out[12]);      /* "145.5000", "7.1000" */
