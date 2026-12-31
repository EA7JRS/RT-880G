/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Dibujo por franjas. No cabe la pantalla entera en la RAM (150 KB): se dibuja una franja de FRANJA líneas, y de ella
 * solo se envían las casillas que han cambiado. La pantalla es la mayor fuente de ruido propio (ficha 06): lo que no
 * cambia no se vuelve a enviar. */
#pragma once
#include <stdint.h>

#define ANCHO 240
#define ALTO 320
#define FRANJA 8
#define CASILLA 40              /* 6 por franja, 240 en total */

typedef uint16_t color_t;
#define RGB(h) ((color_t)(((h) >> 8 & 0xF800) | ((h) >> 5 & 0x07E0) | ((h) >> 3 & 0x001F)))

typedef struct { uint8_t c, w, h; int8_t x, y; uint8_t av; uint16_t en; } glifo_t;
typedef struct { uint8_t alto, sube, n; const glifo_t *g; const uint8_t *b; } fuente_t;

typedef struct { color_t *px; int y0; } lienzo_t;       /* px: ANCHO x FRANJA; y0: su primera línea en la pantalla */

color_t mezcla(color_t a, color_t b, int cob);          /* cob 0 (b) a 15 (a) */
void rect(lienzo_t *l, int x, int y, int w, int h, color_t c);
void caja(lienzo_t *l, int x, int y, int w, int h, int r, color_t c, color_t borde);    /* esquinas redondeadas, borde de 1 */
void linea(lienzo_t *l, int x0, int y0, int x1, int y1, int grueso, color_t c);         /* en octavos de punto */
void aro(lienzo_t *l, int cx, int cy, int r, int grueso, color_t c);                    /* en octavos; grueso >= r: disco */
int texto(lienzo_t *l, const fuente_t *f, int x, int y, const char *s, color_t c);      /* y: arriba; devuelve la x siguiente */
int texto_ancho(const fuente_t *f, const char *s);
/* Lo secundario: con la letra de 15 si cabe en w puntos; si no, con la de 12 y cortado. y, la de la letra de 12 */
void sec(lienzo_t *l, int x, int y, int w, const char *s, color_t c);
void sec_d(lienzo_t *l, int dx, int y, int w, const char *s, color_t c);
const fuente_t *letra_que_cabe(const char *s, int w);   /* la de 15 si cabe en w puntos; si no, la de 12 */
void texto_c(lienzo_t *l, const fuente_t *f, int cx, int y, const char *s, color_t c);
void texto_d(lienzo_t *l, const fuente_t *f, int dx, int y, const char *s, color_t c);

/* Pinta con dibuja y manda por enviar solo lo que ha cambiado. Devuelve los bytes enviados. */
typedef struct { uint32_t huella[ALTO / FRANJA][ANCHO / CASILLA]; uint8_t valida; } refresco_t;
typedef void (*dibuja_fn)(lienzo_t *l, const void *v);
typedef void (*enviar_fn)(int x, int y, int w, int h, const color_t *px, int salto, void *ctx);
uint32_t refrescar(refresco_t *r, dibuja_fn dibuja, const void *v, enviar_fn enviar, void *ctx);

int texto_corta(lienzo_t *l, const fuente_t *f, int x, int y, int w, const char *s, color_t c); /* si no cabe, acaba en ".." */
/* Parte s en líneas de w puntos, por los espacios. Devuelve cuántas; con l a 0 solo las cuenta. */
int parrafo(lienzo_t *l, const fuente_t *f, int x, int y, int w, int alto, int max, const char *s, color_t c);
void triangulo(lienzo_t *l, int ax, int ay, int bx, int by, int cx, int cy, color_t c);                 /* relleno; en octavos */
