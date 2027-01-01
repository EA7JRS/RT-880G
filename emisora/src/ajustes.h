/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Los ajustes y su menú: una sola tabla. Grupos y nombres en orden alfabético (lo comprueban las pruebas). */
#pragma once
#include <stdint.h>
#include "baliza.h"
#include "cw.h"
#include "vfo.h"

#define FM_MEMORIAS 10
typedef struct {
	uint32_t marca;
	uint16_t version, largo;
	bcn_cfg_t bcn;
	uint8_t tema, rumbo_arriba;
	int8_t huso;
	uint8_t programa[4];            /* las cuatro teclas de abajo (funcion_t) */
	uint8_t lateral[2][2];          /* lateral 1 y 2: corta, larga */
	uint8_t alarma[2];
	uint8_t mob, mob_h, mob_m;      /* hombre al agua: se guarda, por si la radio se apaga */
	int32_t mob_lat, mob_lon;
	uint8_t modem;                  /* MODEM_* (modem.h) */
	uint8_t guardia, canal_auto;    /* guardia: un bit por GU_*; canal_auto: DSC va solo al canal propuesto */
	char mmsi[2][10], condado[7];
	int16_t vor_aj;                 /* décimas de grado que esta radio gira el radial */
	/* Sonido y filtros: índices de las listas del menú. Lo que pide cada modo lo dice sonido_de() */
	struct { uint8_t agc, blanker, nr, notch, am_aire, am_oc, cw_ancho, cw_tono, ssb, sql; int8_t graves, agudos, cw_desp; } son;     /* cw_desp: pasos de 50 Hz */
	uint16_t fm_mem[FM_MEMORIAS];   /* radio comercial: emisoras guardadas, en décimas de MHz; 0 libre */
	cw_cfg_t cw;                    /* el manipulador (cw.h) */
	uint8_t region;                 /* 0: la de la posición; 1 a 3: la región de la IARU puesta a mano */
	int8_t trim;                    /* Freq trim: corrección del cristal en décimas de ppm, −50 a +50 (CALIBRACION-CRISTAL.md) */
	uint8_t fec;                    /* FEC_* (ax25.h): cómo salen las tramas APRS; se reciben todas */
	uint8_t fm_trafico;             /* radio comercial, avisos de tráfico del RDS (TA / EON): 0 nada, 1 avisa, 2 cambia de emisora */
	uint8_t luz;                    /* pantalla: índice de luces[] de ajustes.c; 0 siempre encendida */
	uint8_t ars;                    /* desplazamiento automático de repetidores, por la región */
	uint8_t luz_teclas;             /* luz del teclado: 0 apagada, 1 encendida, 2 con la pantalla */
	uint8_t cable;                  /* el cable: 0 la traza de texto, 1 KISS (docs/KISS.md). Va en un hueco de relleno: lo guardado antes vale, y dice 0 */
	uint32_t suma;
} ajustes_t;

typedef enum { AJ_LISTA, AJ_NUMERO, AJ_TEXTO, AJ_ACCION } aj_tipo_t;
typedef enum { GR_AM, GR_APRS, GR_AUDIO, GR_CW, GR_PANTALLA, GR_ECUAL, GR_FM, GR_TECLAS, GR_RADIO, GR_SSB, GR_SISTEMA, GR_GUARDIA, N_GRUPOS } aj_grupo_t;
typedef enum {
	AJ_ALTITUD, AJ_AMBIG, AJ_BCN_MODO, AJ_INDICATIVO, AJ_COMENTARIO, AJ_DAO, AJ_FORMATO, AJ_CADA, AJ_RUTA, AJ_TURNO, AJ_PERFIL, AJ_SSID, AJ_SIMBOLO, AJ_HORA,
	AJ_ANCHO, AJ_DESPL, AJ_PASO, AJ_TONO,
	AJ_RUMBO, AJ_TEMA, AJ_HUSO,
	AJ_ALARMA, AJ_ALARMA_L, AJ_LAT1, AJ_LAT1_L, AJ_LAT2, AJ_LAT2_L, AJ_P1, AJ_P2, AJ_P3, AJ_P4,
	AJ_ACERCA, AJ_FABRICA,
	AJ_AUTOCANAL, AJ_MMSI1, AJ_MMSI2, AJ_CONDADO, AJ_G16, AJ_GDSC, AJ_G406, AJ_GSAME, AJ_VOR,         /* los cuatro AJ_G, en el orden de GU_* */
	AJ_AGC, AJ_BLANKER, AJ_NR, AJ_NOTCH, AJ_AM_AIRE, AJ_AM_OC, AJ_CW_ANCHO, AJ_CW_TONO, AJ_SSB, AJ_SQL, AJ_GRAVES, AJ_AGUDOS, AJ_CW_DESP,       /* en el orden de ajustes_t.son */
	AJ_MODEM,
	AJ_CW_MANIP, AJ_CW_WPM, AJ_CW_PALAS, AJ_CW_PESO, AJ_CW_ACS, AJ_CW_PAUSA, AJ_CW_LOCAL, AJ_CW_PRACT,     /* en el orden de cw_cfg_t */
	AJ_REGION, AJ_FEC,
	AJ_SBC_LOW, AJ_SBC_HIGH, AJ_SBC_SLOW, AJ_SBC_FAST, AJ_SBC_TURN, AJ_SBC_SLOPE, AJ_SBC_TIME,  /* SmartBeaconing Custom: bcn.sbc[0..6] */
	AJ_FM_TRAF,
	AJ_FAVRING,     /* timbre de favoritos (bcn.fav_ring) */
	AJ_RNG,         /* timbre por proximidad (bcn.rng_km) */
	AJ_VOICEALERT,  /* Voice Alert (bcn.voice_alert) */
	AJ_VA_R3,       /* Voice Alert: subtono propio de Región 3 (bcn.va_r3_tono10) */
	AJ_POPUP,       /* tarjeta emergente de RX (bcn.popup) */
	AJ_LUZ, AJ_LUZ_TECLAS, AJ_ARS, AJ_TRIM, AJ_CABLE,  /* tiempo de la luz de la pantalla; luz del teclado */
} aj_id_t;
int aj_luz_ms(const ajustes_t *a);      /* cuánto sigue encendida la pantalla sin tocar nada; 0 siempre */
typedef struct {
	const char *nombre, *ayuda;
	uint8_t grupo, tipo, id;
	int16_t min, max;
} ajuste_t;
extern const ajuste_t ajuste[];
extern const int n_ajustes;
extern const char *const aj_grupo[N_GRUPOS], *const aj_grupo_que[N_GRUPOS];

void ajustes_fabrica(ajustes_t *a);
void ajustes_sella(ajustes_t *a);
int ajustes_buenos(const ajustes_t *a);         /* 0: dañados o de otra versión; usar los de fábrica */

/* Paso, tono, desplazamiento y ancho de FM son del canal que se tiene delante. */
int aj_del_canal(int id);
int aj_lee(const ajustes_t *a, const canal_t *c, int id);
void aj_pon(ajustes_t *a, canal_t *c, int id, int v);
char *aj_texto(ajustes_t *a, int id, int *max);
void aj_valor(const ajustes_t *a, const canal_t *c, const ajuste_t *j, char *out, int max);     /* como se ve */
/* Búsqueda rápida: cifras del teclado (22 = "ab", "ca"...) contra el principio de cada palabra. Devuelve cuántos. */
int aj_busca(const char *cifras, uint8_t *idx, int max);
int aj_en_grupo(int g, uint8_t *idx, int max);
