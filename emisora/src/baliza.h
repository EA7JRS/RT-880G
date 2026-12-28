/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Baliza APRS: cuándo toca y la trama. La posición y la hora vienen del GPS (core/wavexplus/src/gps.c).
 *
 * Cuatro formas de decidir el momento, y de dónde sale cada una:
 *   FIJA    cada N segundos, sorteada entre el 80 y el 100 % para no coincidir siempre con el mismo (aprx)
 *   SMART   SmartBeaconing de HamHUD, con las tablas de WAVE-X+; pendiente de giro en grados por mph (Dire Wolf)
 *   TURNO   a un segundo fijo de la hora UTC (el SLOT de Dire Wolf): cada estación, el suyo. Necesita hora de GPS
 *   OFF     solo a mano
 * La marca de hora es HHMMSSh, como en el iGate. */
#pragma once
#include <stdint.h>

enum { BCN_OFF, BCN_FIJA, BCN_SMART, BCN_TURNO, N_BCN };
enum { SB_NORMAL, SB_PIE, SB_BICI, SB_COCHE, SB_BARCO, SB_CUSTOM, N_SB };
/* SmartBeaconing Custom (perfil SB_CUSTOM): los mismos 7 parámetros que el FT5DE / WAVE-X+:
 * velocidad baja km/h, alta km/h, ritmo lento min, ritmo rápido s, ángulo de giro °, pendiente, tiempo de giro s */
extern const uint8_t baliza_sbc_def[7], baliza_sbc_min[7], baliza_sbc_max[7];
enum { TURNO_AUTO = 0xFFFF };

typedef struct {
	char indicativo[7]; uint8_t ssid;
	char ruta[32];          /* "WIDE1-1,WIDE2-1"; vacía, directa */
	char comentario[44];
	uint8_t modo;           /* BCN_* */
	uint16_t cada_s;        /* FIJA y TURNO: 60 a 3600 */
	uint16_t turno_s;       /* TURNO: segundo dentro del intervalo; TURNO_AUTO, el que da el indicativo */
	uint8_t perfil;         /* SMART: SB_* */
	uint8_t sbc[7];         /* SB_CUSTOM: velocidad baja/alta, ritmo lento/rápido, ángulo, pendiente, tiempo (como el FT5DE) */
	uint8_t fav_ring;       /* timbre de favoritos (CALL RINGER del FT5DE): avisa al oír una estación anclada (EST_FAV) */
	uint8_t rng_km;         /* timbre por proximidad (RNG RINGER del FT5DE): km; 0 apagado. Avisa al entrar una estación en rango */
	uint8_t voice_alert;    /* Voice Alert (FT5DE): 1, la baliza sale con el CTCSS de la región y se avisa de las estaciones oídas con ese tono (alcance simplex de voz) */
	uint16_t va_r3_tono10;  /* Voice Alert en Región 3: CTCSS a elegir (0.1 Hz); 0, se usa 136,5 Hz. En R1 y R2 el tono es fijo */
	uint8_t popup;          /* tarjeta emergente de RX (estilo Yaesu): 0 Off, 1 3 s, 2 5 s, 3 10 s, 4 Hold. Estación nueva y mensaje, coloreadas por clase */
	uint8_t formato;        /* FMT_* de aprs_fmt.h */
	uint8_t hora;           /* 1: con marca de hora (Mic-E no la admite) */
	uint8_t dao, amb, altitud;
	char sim_t, sim_c;      /* 0: el que corresponda al SSID */
	int32_t lat_e5, lon_e5; /* posición escrita a mano */
	uint8_t a_mano;         /* 1: usar esa, y no la del GPS */
} bcn_cfg_t;

typedef enum { BCN_LISTA, BCN_APAGADA, BCN_SIN_INDICATIVO, BCN_SIN_GPS, BCN_MAL_FIX, BCN_SIN_HORA, BCN_TX_CERRADA } bcn_espera_t;

typedef struct {
	bcn_cfg_t cfg;
	uint32_t desde_ms;      /* desde la última */
	uint32_t sorteo;        /* el azar de FIJA */
	uint16_t objetivo_s;    /* lo sorteado */
	uint16_t rumbo10;       /* el de la última */
	int32_t turno_hecho;    /* último turno servido, -1 ninguno */
	uint8_t primera;        /* ya hubo una desde el encendido */
	uint16_t reintento_ms;
	uint32_t enviadas;
	uint8_t ult_h, ult_m, ult_s, ult_hay;
} baliza_t;

void baliza_inicio(baliza_t *b, const bcn_cfg_t *cfg, uint32_t semilla);
void baliza_config(baliza_t *b, const bcn_cfg_t *cfg);   /* cambiar los ajustes en marcha: no provoca una baliza */
bcn_espera_t baliza_espera_mano(const baliza_t *b, int tx_abierta);     /* lo que retiene una pedida a mano: ni el modo ni la hora */
/* Llamar a menudo. Devuelve 1 cuando toca: entonces baliza_trama() y, según salga, baliza_hecha() o baliza_ocupado(). */
int baliza_tic(baliza_t *b, uint32_t ms, int tx_abierta);
void baliza_hecha(baliza_t *b);
void baliza_ocupado(baliza_t *b);               /* canal ocupado: otra vez en 5 s, sin mover los turnos */
bcn_espera_t baliza_espera(const baliza_t *b, int tx_abierta);
const char *baliza_motivo(bcn_espera_t e);
uint32_t baliza_falta_s(const baliza_t *b);     /* segundos para la próxima, si nada la retiene */
int baliza_trama(const baliza_t *b, uint8_t *out, int max);     /* AX.25 sin FCS; 0 si no hay qué enviar */

/* Voice Alert: subtono por región IARU (convención APRS). Europa/R1 (y R3) 136,5 Hz; América/R2 100,0 Hz. Frecuencia 144,800 en R1. */
#define BALIZA_VA_R1_TONO10 1365u               /* Región 1 y 3: CTCSS 136,5 Hz */
#define BALIZA_VA_R2_TONO10 1000u               /* Región 2: CTCSS 100,0 Hz */
uint16_t baliza_va_ctcss10(const bcn_cfg_t *c); /* el CTCSS de Voice Alert de la región puesta (bandas_region): R1/R3 136,5, R2 100,0; R3 con tono propio si va_r3_tono10 != 0 */
uint16_t baliza_va_tono10(const baliza_t *b);   /* ese CTCSS si Voice Alert está activo, para que la placa lo ponga al transmitir; 0, el del canal */

uint32_t baliza_error_ms(void);                 /* lo que puede haberse ido el reloj desde la última hora del GPS */
int baliza_hora_vale(void);                     /* 1: la hora sirve para marcar tramas y para los turnos */
uint16_t baliza_turno(const bcn_cfg_t *c);      /* el segundo que toca dentro del intervalo */
uint16_t baliza_intervalo(uint16_t s);          /* TURNO: el divisor de una hora más cercano */
