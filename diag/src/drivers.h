/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef DRIVERS_H
#define DRIVERS_H
#include <stdbool.h>
#include <stdint.h>
#include "policy.h"

void     bk_pins(void);
bool     bk_write(enum bk_chip c, uint8_t reg, uint16_t val);
/* AM, banda lateral y telegrafía, después de bk_receive() con el oscilador ya en su sitio (radio/src/lineal.h) */
bool     bk_afina(uint32_t hz);          /* recibiendo: mueve el oscilador un poco, sin tocar nada más */
bool     bk_lineal(uint16_t r43, uint16_t r47, bool fi_cero, bool de_fabrica);
bool     bk_ganancia(uint16_t r13);
bool     bk_lineal_leido(uint16_t puesto[3], uint16_t leido[3]);        /* 0x47, 0x43 y 0x7E: lo escrito y lo releído; true, iguales */
/* una receta de AM, para probarla sin volver a sintonizar */
bool     bk_receta(uint16_t r43, uint16_t r47, uint16_t r48, uint16_t r7e, uint16_t r2b, uint16_t r3d, bool afc);
bool     bk_audio_plano(bool plano);   /* el chip A, sin sus filtros ni su desénfasis de recepción; bk_receive() los repone */
uint16_t bk_read(enum bk_chip c, uint8_t reg);
bool     bk_off(enum bk_chip c);         /* apaga y comprueba leyendo */
bool     bk_present(enum bk_chip c);     /* escribe y relee 0x38 dormido */
bool     bk_receive(uint32_t hz);        /* solo el chip A */

enum cmx_result { CMX_OTHER_MODEM, CMX_ABSENT, CMX_BUS, CMX_OK };
enum cmx_result cmx_probe(uint16_t *status);

enum si_result { SI_BUS_STUCK, SI_NO_ACK, SI_TIMEOUT, SI_ERROR, SI_OK };
enum si_result si_probe(uint8_t reply[8]);

void     nor_pins(void);
uint32_t nor_id(void);
uint32_t nor_status(void);               /* 05h, 35h y 15h, en ese orden */
bool     nor_security_blank(uint32_t *crc); /* zona que la copia por cable no incluye */
bool     nor_read(uint32_t addr, uint8_t *buf, unsigned n);

void     keys_pins(void);
uint16_t keys_scan(void);                /* bit = columna·4 + fila */
const char *key_name(unsigned bit);

void     lcd_test(void);
#endif
