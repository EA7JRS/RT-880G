/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Bandas, receptor que atiende cada frecuencia y permisos de transmisión (docs/normas/BANDAS.md). */
#pragma once
#include <stdint.h>

typedef enum { M_FM, M_AM, M_LSB, M_USB, M_CW, M_APRS, M_WFM, N_MODOS } modo_t;
typedef enum { RX_NINGUNO, RX_BK4819, RX_SI4732 } receptor_t;

typedef struct {
	const char *nombre;
	uint32_t de, a;         /* Hz */
	uint32_t inicio;        /* donde se abre la primera vez */
	uint32_t paso;
	uint8_t modo;
	uint8_t donde;          /* regiones de la IARU en las que existe: un bit por región (1, 2, 4) */
} banda_t;

/* La región de la IARU en la que está la radio (1 a 3): de ella salen los bordes de las bandas y lo que se puede emitir.
 * 1: Europa, África, Oriente Medio y el norte de Asia. 2: América. 3: el resto de Asia y Oceanía. */
void bandas_region(int r);
int bandas_region_ahora(void);
/* ARS: 1 si hz es una salida de repetidor en la región; despl, el desplazamiento de su entrada (0 si no lo es) */
int ars_despl(uint32_t hz, int32_t *despl);

extern const int n_bandas;
const banda_t *banda(int i);                    /* como es en la región puesta; a == 0: ahí no existe */
int banda_de(uint32_t hz);                      /* índice, o -1 si no cae en ninguna */
receptor_t receptor_de(uint32_t hz, modo_t m);  /* quién la recibe; RX_NINGUNO si no se puede */
/* La ayuda a la navegación que hay en esa frecuencia, 108,000 a 117,975 MHz */
typedef enum { NAV_NO, NAV_VOR, NAV_ILS } nav_t;
nav_t nav_en(uint32_t hz);
int modo_vale(uint32_t hz, modo_t m);

/* ¿Se puede transmitir ahí? Solo mira la norma de la región y lo medido en el equipo: el cierre general de TX va aparte. */
typedef enum {
	TX_SI,
	TX_FUERA,       /* no es banda de radioaficionado en esa región */
	TX_EQUIPO,      /* la radio no puede hacerlo limpio (6 m y 4 m), o no llega (telegrafía por debajo de 10 m) */
	TX_SEGMENTO,    /* dentro de la banda, pero el plan de la región no pone eso ahí */
	TX_MEDIR,       /* 70 cm y 1,25 m: falta medir los armónicos de esta radio */
	TX_CB,          /* CB-27: canal y modulación válidos, pero el equipo aún no es conforme con EN 300 433 (cb27.h) */
} permiso_t;
typedef enum { TX_FM, TX_DATOS, TX_CW } tx_tipo_t;      /* voz en FM; APRS, que sale solo; telegrafía A1A */
permiso_t tx_permiso(uint32_t hz, uint32_t ancho_hz, tx_tipo_t que);
/* voz en FM con Voice Alert (bcn.voice_alert): en la frecuencia de APRS (144,800; 144,390 en la Región 2) una llamada
 * corta de voz es parte de APRS, aunque el tramo de datos no admita voz (bandplan_voice_alert de WAVE-X+). Manuel, 2027-01-02 */
permiso_t tx_permiso_voz(uint32_t hz, uint32_t ancho_hz, int voice_alert);
const char *tx_motivo(permiso_t p, tx_tipo_t que);      /* corto, para la pantalla */
#define CW_ANCHO 200u   /* lo que ocupa la telegrafía a mano, con margen */
