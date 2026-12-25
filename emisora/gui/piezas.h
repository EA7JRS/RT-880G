/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo que comparten las pantallas */
#pragma once
#include "fuentes.h"
#include "pantalla.h"

typedef struct { color_t fondo, panel, borde, tecla, tborde, verde, cian, ambar, rojo, texto, tenue, apagado, panelb; uint8_t noche; } tema_t;
typedef struct { char t[64]; int n; } txt_t;
void mas(txt_t *o, const char *s);
void num(txt_t *o, int32_t v, int cifras);
void deci(txt_t *o, int32_t v, int dec);                /* v x 10^-dec */
void hms(txt_t *o, int h, int m, int s);                /* s < 0: sin segundos */
const char *rosa(int grados);
void insignia(lienzo_t *l, const tema_t *t, int x, int y, int w, const char *s, color_t c, int llena);
void dato(lienzo_t *l, const tema_t *t, int x, int y, int w, const char *nombre, const char *valor, color_t c);
void polar(int cx, int cy, int r, int g, int *x, int *y);

void pestanas(lienzo_t *l, const tema_t *t, int cual);
void baliza_linea(lienzo_t *l, const vista_t *v, const tema_t *t, int y);
void barra(lienzo_t *l, const tema_t *t, int n, int ver, int arriba);     /* por dónde va la lista */
int primera(int sel, int n, int ver);

void mapa(lienzo_t *l, const vista_t *v, const tema_t *t);
void simbolo(lienzo_t *l, const tema_t *t, int x, int y, char tab, char cod);
void lejos(txt_t *o, uint32_t m);
void edad(txt_t *o, uint32_t s);
int aqui(const vista_t *v, int32_t *la, int32_t *lo);
void altitud(lienzo_t *l, const vista_t *v, const tema_t *t);
void menu_f(lienzo_t *l, const vista_t *v, const tema_t *t);
void ajustes_grupos(lienzo_t *l, const vista_t *v, const tema_t *t);
void ajustes_lista(lienzo_t *l, const vista_t *v, const tema_t *t);
void acerca(lienzo_t *l, const vista_t *v, const tema_t *t);
void estaciones(lienzo_t *l, const vista_t *v, const tema_t *t);
void ficha(lienzo_t *l, const vista_t *v, const tema_t *t);
void mensajes(lienzo_t *l, const vista_t *v, const tema_t *t);
void charla(lienzo_t *l, const vista_t *v, const tema_t *t);
void escribir(lienzo_t *l, const vista_t *v, const tema_t *t);
void rapidos(lienzo_t *l, const vista_t *v, const tema_t *t);
