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
} banda_t;

extern const banda_t bandas[];
extern const int n_bandas;

int banda_de(uint32_t hz);                      /* índice, o -1 si no cae en ninguna */
receptor_t receptor_de(uint32_t hz, modo_t m);  /* quién la recibe; RX_NINGUNO si no se puede */
/* La ayuda a la navegación que hay en esa frecuencia, 108,000 a 117,975 MHz */
typedef enum { NAV_NO, NAV_VOR, NAV_ILS } nav_t;
nav_t nav_en(uint32_t hz);
int modo_vale(uint32_t hz, modo_t m);

/* ¿Se puede transmitir ahí en FM? Solo mira la norma y lo medido en el equipo: el cierre general de TX va aparte. */
typedef enum {
	TX_SI,
	TX_FUERA,       /* no es banda de radioaficionado en España */
	TX_EQUIPO,      /* la radio no puede hacerlo limpio (6 m y 4 m) */
	TX_SEGMENTO,    /* dentro de la banda, pero ahí no se hace FM: telegrafía, balizas, satélites */
	TX_MEDIR,       /* 70 cm: falta medir los armónicos de esta radio */
} permiso_t;
permiso_t tx_permiso(uint32_t hz, uint32_t ancho_hz);
const char *tx_motivo(permiso_t p);             /* corto, para la pantalla */
