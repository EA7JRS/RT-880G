/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las pantallas. Solo leen: no cambian nada de lo que muestran. */
#pragma once
#include "faros.h"
#include "ajustes.h"
#include "alerta.h"
#include "altura.h"
#include "aprs.h"
#include "modem.h"
#include "editor.h"
#include "escucha.h"
#include "funciones.h"
#include "lienzo.h"
#include "pasos.h"
#include "same.h"
#include "acars.h"
#include "rastro.h"
#include "vfo.h"
#include "b406.h"
#include "dsc.h"

enum { P_OPERACION, P_BRUJULA, P_GPS, P_RELOJ, P_BALIZA, P_ESTACIONES, P_FICHA, P_MENSAJES, P_CHARLA, P_ESCRIBIR, P_RAPIDOS, P_ALTURA, P_FMENU, P_AJUSTES, P_GRUPO, P_BUSCA, P_ACERCA, P_MAPA, P_GUARDIA, P_DSC, P_DSC1, P_EPIRB, P_EPIRB1, P_BUSCAR, P_SAME, P_SAT, P_SAT1, P_FM, P_DIAG, P_ASL, P_ACARS, N_PANTALLAS };
enum { TEMA_OSCURO, TEMA_CLARO, TEMA_NOCHE, N_TEMAS };

/* Búsqueda de una baliza por su señal: el último minuto, y dónde se ha oído más fuerte */
#define N_SENAL 60
typedef struct { int16_t h[N_SENAL]; uint8_t n, hay_pico, atenua, pita; int16_t pico; int32_t pla, plo; uint16_t ms; uint8_t en406; } busca_t;
#define N_SAME 4
typedef struct { same_msg_t m; uint32_t s; uint8_t mia; } same_oida_t;
#define N_ACARS 4
typedef struct { acars_t m; uint32_t s; } acars_oida_t;
#define ACARS_N 4
extern const uint32_t acars_hz[ACARS_N];        /* los canales de ACARS que se escuchan, uno cada vez */

/* Radio comercial: lo que se está tecleando, la lista de guardadas y la búsqueda en marcha */
typedef struct { char tec[5]; uint8_t n_tec, lista, sel; int8_t busca; uint8_t salto; } fm_radio_t;   /* salto: en la emisora de otra red que da tráfico (EON) */

/* DIAG: lo que mide la radio, como «Radio check» de WAVE-X+. Lo rellena la placa; «hay» a 0, sin placa (el simulador) */
typedef struct {
	uint8_t hay, rec;               /* quién recibe: 1 el BK4819, 2 el SI4732, 0 nadie */
	uint8_t ruido, glitch, snr, sql;
	int16_t dbm, ganancia, vacio;        /* dB del receptor (AM, SSB y CW); canal vacío aprendido, dBm (0: aún no) */
	uint8_t pila_dv, reloj120, guarda, gps, arranque;       /* batería, décimas de voltio; arranque: ARR_* */
	uint8_t hick; int16_t hick_ppm; /* reloj frente al GPS: medido, y cuánto */
	uint16_t libre;                 /* pila del programa sin tocar nunca, bytes */
	uint8_t hay_sinad; int16_t sinad10, psof10;     /* SINAD con un tono de 1 kHz, normal y psofométrico, décimas de dB */
	uint32_t s;                     /* encendida desde hace */
} diag_t;
enum { ARR_OTRO, ARR_ENCENDIDA, ARR_CUELGUE, ARR_PROGRAMA };

typedef struct {
	uint8_t cual, tema;
	diag_t diag;
	const vfo_t *vfo;
	const aprs_t *aprs;
	int dbm;                /* del VFO activo */
	uint8_t abierto;        /* hay señal: silenciador abierto */
	uint8_t bateria;        /* 0 a 100 */
	uint8_t tx_abierta;     /* 0: TX cerrada por el firmware (hasta superar la puerta P3) */
	uint8_t region;         /* de la IARU, 1 a 3 */
	const cw_t *cw;         /* telegrafía: lo que hace el manipulador */
	int8_t huso;            /* horas respecto a UTC, para la hora local */
	uint8_t rumbo_arriba;
	faro_t faro;            /* la emisora VOR que se oye, si está en los datos */
	struct { char nombre[10]; int32_t lat_e5, lon_e5; uint8_t hay; } destino;       /* STN: hacia dónde */
	uint8_t sel;            /* fila elegida: estaciones, conversaciones o textos rápidos */
	uint8_t orden;          /* ORD_*, de las estaciones */
	uint8_t boton;          /* el elegido de los tres de abajo */
	char con[10];           /* ficha, conversación y destinatario */
	uint8_t con_obj;        /* la ficha es de un objeto */
	const editor_t *ed;
	const char *titulo;     /* P_ESCRIBIR: lo que se escribe, si no es un mensaje */
	uint8_t solo_wx;        /* S.LIST: solo estaciones meteorológicas */
	uint8_t desliza;        /* conversación: mensajes que quedan por debajo */
	const ajustes_t *aj;
	const altura_t *alt;
	uint8_t fpag, asigna;   /* menú F: página; función por asignar a una tecla */
	uint8_t grupo, edita;   /* ajustes: grupo abierto; 1 cambiando el valor */
	char busca[10];
	uint8_t bloqueo;
	char aviso[28];         /* "" ninguno */
	/* clases de la tarjeta emergente de RX (pop.cls) */
#define POP_POS 0
#define POP_OBJ 1
#define POP_WX  2
#define POP_MSG 3
	struct { char head[18], l1[12], l2[40]; uint8_t cls; uint16_t ms; } pop;        /* EA7JRS: tarjeta emergente de RX coloreada por clase (POP_*); estación nueva o mensaje; ms 0: ninguna */
	const rastro_t *rastro;
	uint8_t alcance;        /* mapa: índice en alcance_m */
	uint32_t mob_s;         /* mapa y brújula: desde cuándo, si es de esta vez */
	const alertas_t *al;
	const escucha_t *esc;
	const busca_t *bus;
	const pasos_t *pas;
	const fm_radio_t *fm;
	const same_oida_t *same; uint8_t n_same;
	const acars_oida_t *acars; uint8_t n_acars, acars_canal;
	char elegida[16];       /* DSC y 406: cuál, por su nombre; si entra otra, la elección no se mueve */
	uint16_t oir_canal;     /* DSC: escuchando en este canal en vez del 70 */
	uint8_t dsc_banda;      /* DSC: 0 el canal 70; 1 a DSCHF_N, dschf_hz[dsc_banda - 1] en USB */
	uint8_t pag;            /* satélite: página */
	uint8_t pregunta;       /* el aviso espera OK o BACK */
	struct { uint32_t nodo; uint8_t act; const uint8_t *mem; } asl;   /* AllStarLink: el nodo tecleado, la orden elegida y los últimos nodos (asl.h) */
} vista_t;

extern const uint32_t alcance_m[];
extern const int n_alcances;
extern const char *const textos_rapidos[];
extern const int n_rapidos;
int lista_est(const vista_t *v, uint8_t idx[N_EST]);      /* las de S.LIST, en su orden */
int lista_dsc(uint8_t ix[]);                               /* lo más reciente, primero */
int lista_406(uint8_t ix[]);
void dsc_nombre(int i, char out[16]);
int dsc_canal(const dsc_call_t *c);                      /* en cuál escuchar: el que dice, o el 16 en socorro y urgencia */
int donde_dsc(const vista_t *v, const uint8_t *ix, int n);
int donde_406(const vista_t *v, const uint8_t *ix, int n);
int donde_sat(const vista_t *v, const uint8_t *ix, int n);
void pantalla(lienzo_t *l, const void *vista);
