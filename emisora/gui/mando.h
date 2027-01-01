/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que hace cada tecla en cada pantalla. Sin nada de la placa: recibe pulsaciones y cambia el estado.
 *
 *   OK        entra, elige o acepta          mantener: menú F (en Operación y en el menú F, los ajustes)
 *   BACK      vuelve; en Operación, A/B      mantener: a Operación
 *   subir / bajar   sintoniza, mueve la lista o cambia el valor
 *   *  #      izquierda y derecha; en Operación, modo y VFO/MR; al escribir, borrar y Aa1
 *   mantener *      bloquea y desbloquea
 *   mantener 1 a 4  las cuatro teclas de abajo de la pantalla
 *   laterales 1 y 2 en CW (Operación): el manipulador; ahí no hacen su función */
#pragma once
#include "pantalla.h"
#include "same.h"
#include "teclas.h"

typedef struct { uint8_t cual, sel, boton, con_obj, grupo, solo_wx, pag; char con[10], elegida[16]; } paso_t;
typedef struct {
	ajustes_t aj;
	vfo_t vfo;
	aprs_t aprs;
	editor_t ed;
	altura_t alt;
	rastro_t rastro;
	vista_t v;
	paso_t hist[8]; uint8_t n_hist;
	int16_t antes;                  /* el valor de un ajuste antes de tocarlo */
	uint8_t escribe;                /* qué se está escribiendo */
	uint8_t id_texto;
	uint16_t aviso_ms;
	uint8_t guardar;                /* 1: los ajustes han cambiado; el firmware los guarda y lo pone a 0 */
	uint16_t rastro_ms;
	alertas_t al;
	escucha_t esc;
	busca_t bus;
	pasos_t pas;
	barrido_t *bar;                 /* barrido_mem: solo vale con SCOPE a la vista (bar_vivo) */
	uint32_t bar_hz; uint8_t bar_vivo, bar_vano, bar_max, bar_fija;   /* dónde estaba y cómo, para abrirlo otra vez */
	fm_radio_t fm;
	canal_t fm_antes; uint8_t fm_dentro, fm_lado;   /* lo que había en el VFO al abrir la radio comercial; vuelve al salir */
	same_oida_t same[N_SAME];
	sintonia_t sint;                /* lo que hay que tener sintonizado ahora */
	uint32_t vor_leido;             /* vorid.n con el que se buscó */
	uint32_t fm_puesta;             /* la emisora comercial de la que es el RDS que se enseña */
	uint32_t ta_casa, ta_alli, ta_ms;       /* «FM traffic» Switch: de dónde se salió, a dónde, cuánto lleva */
	uint8_t ta_visto, ta_antes, alarma_antes;
	uint32_t vor_puesto;            /* la emisora para la que están los decodificadores */
	uint32_t callado_ms, s;         /* canal marino sin señal; último segundo dado a los decodificadores */
	uint8_t sigue;                  /* GO TO: la estación destino se mueve */
	cw_t cw;                        /* telegrafía: el manipulador y el transmisor */
	struct { uint16_t fcs, len; uint32_t ms; uint8_t de; } oidas[4];        /* las últimas tramas, y por dónde entraron: 1 el CMX868, 2 el procesador */
	uint32_t reloj_ms;
	struct { int8_t dir; uint8_t parada; uint16_t t, tecla_ms; } scan;    /* SCAN: hacia dónde; parada en una señal; ms del paso; ms desde la última ▲▼ */
	uint32_t ars_hz;                /* ARS: la frecuencia en la que se miró por última vez */
	uint32_t luz_ms;                /* desde la última tecla, para apagar la pantalla */
	uint8_t sin_manipulador;        /* 1: no hay manipulador (receptor solo): en CW las laterales siguen con sus funciones */
} mando_t;

void mando_inicio(mando_t *m, const ajustes_t *guardados, const memoria_t *mem, int n_mem, uint32_t semilla);   /* guardados: 0 o dañados, los de fábrica */
void mando_tecla(mando_t *m, pulsa_t p);
/* Lo que mide el receptor en lo que está sintonizado. Llamar antes de mando_tic(). */
void mando_senal(mando_t *m, int dbm, int abierto);
/* SCOPE: el nivel medido en la frecuencia que pidió mando_sintonia() con mide a 1, ya asentado */
int mando_nivel(mando_t *m, uint32_t hz, int dbm);     /* 1: acabó una pasada; es el momento de pintar */
void mando_emisora(mando_t *m, uint32_t hz);            /* radio comercial: la búsqueda ha parado en hz; 0, no hay ninguna */
sintonia_t mando_sintonia(const mando_t *m);            /* después de mando_tic(): a dónde, en qué modo y con qué decodificador */
uint16_t mando_tono(const mando_t *m);                  /* Hz que ha de sonar ahora por alerta o búsqueda; 0 nada */
void mando_ptt(mando_t *m);             /* han apretado la PTT: aquí solo avisa de que está cerrada */
/* Telegrafía. Cada milisegundo (o poco más), con lo que hay apretado en las dos teclas laterales, sin esperar a
 * mando_tecla(). CW_ABAJO: portadora en la frecuencia del VFO (rampa de 5 ms en la potencia). CW_ARRIBA: sigue en
 * transmisión, sin portadora. CW_RX: a recibir. Nunca da portadora con la TX cerrada, fuera del tramo de telegrafía
 * de la región o en práctica. El tono local, por mando_tono(); su volumen (1 a 3), en m->cw.suena. */
cw_estado_t mando_manipula(mando_t *m, uint32_t ms, int lat1, int lat2);
int mando_region(const mando_t *m);     /* 1 a 3: la puesta a mano, o la de la posición, o la del huso horario */
int mando_tic(mando_t *m, uint32_t ms, uint8_t *trama, int max);        /* como aprs_tic */
/* Una trama AX.25 (sin FCS) que ha leído el CMX868. Las del procesador las recoge mando_tic() de modem.h; si los dos
 * leen la misma, entra una vez. Devuelve lo que aprs_oida(); 0 también si era la del otro */
extern void (*mando_turno)(void);        /* si se pone, se llama antes de abrir SCOPE: su memoria va a usarse */
extern void (*mando_al_oir)(const uint8_t *f, int len);       /* si se pone, se llama con cada trama APRS que entra, ya apuntada en la lista */
int mando_oida(mando_t *m, const uint8_t *f, int len);
int mando_oida_tono(mando_t *m, const uint8_t *f, int len, uint16_t tono10);     /* Voice Alert: CTCSS medido de la recepción (0.1 Hz; 0 desconocido) */
void mando_aviso(mando_t *m, const char *s);
/* Luces: la pantalla (se apaga sola según Backlight; una tecla la enciende y no hace nada más) y el teclado */
int mando_luz(const mando_t *m);
void mando_scan(mando_t *m, int dir);    /* SCAN: ±1 empieza hacia arriba o abajo, 0 para */
int mando_luz_teclas(const mando_t *m);
void mando_funcion(mando_t *m, int fn);
