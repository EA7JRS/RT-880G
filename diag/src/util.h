/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lógica sin hardware: se prueba en el PC. */
#ifndef UTIL_H
#define UTIL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint32_t crc32_update(uint32_t crc, const uint8_t *p, size_t n); /* como zlib; empieza en 0 */

struct samples { uint16_t min, max, mean; uint32_t rms_x10; unsigned clipped; };
struct samples samples_stats(const uint16_t *v, size_t n);

/* BK4819 A: ruta de recepción. false si la frecuencia no tiene ruta. */
bool rx_route(uint32_t hz, uint16_t *reg33, bool *relay);

/* Entero decimal estricto, hasta el final de la cadena. */
bool parse_u32(const char *s, uint32_t *out);

const char *side_key_name(int adc);

/* Resumen de NMEA. No conserva coordenadas ni hora. */
struct nmea {
    char line[96]; uint8_t len; bool in_line;
    uint32_t good, bad_sum, too_long, gsv_seen;
    char talkers[4][3]; uint8_t n_talkers;
    uint8_t in_view, used, fix;
    uint8_t antenna;             /* 0 sin aviso, 1 OK, 2 OPEN, 3 SHORT */
};
void nmea_init(struct nmea *n);
void nmea_byte(struct nmea *n, uint8_t c);
#endif
