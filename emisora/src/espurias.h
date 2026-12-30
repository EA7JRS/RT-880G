/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Espurias del transmisor en las bandas de aficionado: Reglamento de Radiocomunicaciones de la UIT, apéndice 3
 * (rev. CMR-12), tabla I (docs/normas/ESPURIAS.md). Por debajo de 30 MHz, servicio de aficionados (también banda
 * lateral): 43 + 10·log(PEP) dB o 50 dB, lo que sea menos estricto. Desde 30 MHz, la fila general: 43 + 10·log(P) o
 * 70 dBc. Sirve para comprobar las medidas y decir cuánto filtro externo hace falta; no cambia lo que se emite. */
#pragma once
#include <stdint.h>

int db10_mw(uint32_t mw);                       /* 10·log10(mw) en décimas de dB, redondeado hacia arriba; 0 con 0 */
/* Atenuación mínima de las espurias bajo la potencia (PEP en banda lateral), en décimas de dB, para un transmisor
 * de aficionado en f_hz con mw de potencia */
int af_atenuacion_ddb(uint32_t f_hz, uint32_t mw);
/* Cuánto filtro externo hace falta, en décimas de dB, con una espuria medida a medido_ddbc (p. ej. −207 = −20,7 dBc);
 * 0 si ya cumple */
int af_filtro_ddb(uint32_t f_hz, uint32_t mw, int medido_ddbc);
