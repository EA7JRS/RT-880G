/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* ACARS, los mensajes de texto entre avión y tierra (ARINC 618): MSK a 2400 baudios (tonos de 1200 y 2400 Hz) sobre AM,
 * en Europa en 131,725 y 131,525 MHz. Solo recepción. Entra el audio de AM a ACARS_FS muestras por segundo; solo enteros.
 *
 * Cómo: un oscilador de 1800 Hz enganchado a la señal da a la vez la portadora y el reloj (un bit son 3/4 de su vuelta), y
 * los bits salen alternos de sus dos mitades, cada uno con un filtro de medio coseno. Es la idea de acarsdec (Thierry
 * Leconte, GPL-2), escrita de nuevo. Cada letra lleva paridad impar y el bloque un CRC de 16 bits: con una o dos letras
 * tocadas, se arreglan probando sus bits (con tres, el CRC dejaría pasar un arreglo falso de cada cien). */
#pragma once
#include <stdint.h>
#ifndef ACARS_FS
#define ACARS_FS 12000          /* la del audio de PA5; también vale 8000 */
#endif
#define ACARS_TEXTO 220
typedef struct {
	char modo, matricula[8], acuse, etiqueta[3], bloque;    /* matricula: sin los puntos de relleno */
	char numero[5], vuelo[7];                               /* solo del avión a tierra; "" si no */
	uint8_t de_tierra, sigue, arreglados;                   /* sigue: falta otro bloque (ETB); arreglados: bits cambiados */
	uint8_t n;
	char texto[ACARS_TEXTO + 1];                            /* con '\\n' por cada salto de línea */
} acars_t;
typedef struct { uint32_t bloques, buenos, arreglados; } acars_cuenta_t;       /* bloques: con principio y fin */
extern acars_cuenta_t acars_cuenta;
void acars_inicio(void);
void acars_muestras(const int16_t *x, int n);
int acars_saca(acars_t *m);                                     /* 1: un bloque bueno, una vez */
int acars_ocupado(void);                                        /* está entrando un bloque */
int acars_lee(const uint8_t *b, int n, acars_t *m);            /* los bytes de tras SOH hasta el CRC incluido: 1 bueno */
const char *acars_que(const char *etiqueta);                    /* lo que dice la etiqueta, o "" */
