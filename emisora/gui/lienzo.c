/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "lienzo.h"

color_t mezcla(color_t a, color_t b, int cob)
{
	if (cob >= 15) return a;
	if (cob <= 0) return b;
	const int m = cob, n = 15 - cob;
	const int r = ((a >> 11) * m + (b >> 11) * n + 7) / 15;
	const int g = ((a >> 5 & 63) * m + (b >> 5 & 63) * n + 7) / 15;
	const int z = ((a & 31) * m + (b & 31) * n + 7) / 15;
	return (color_t)(r << 11 | g << 5 | z);
}
static void punto(lienzo_t *l, int x, int y, color_t c, int cob)
{
	y -= l->y0;
	if (x < 0 || x >= ANCHO || y < 0 || y >= FRANJA) return;
	color_t *p = l->px + y * ANCHO + x;
	*p = mezcla(c, *p, cob);
}
void rect(lienzo_t *l, int x, int y, int w, int h, color_t c)
{
	int a = y - l->y0, b = a + h;
	if (a < 0) a = 0;
	if (b > FRANJA) b = FRANJA;
	if (x < 0) { w += x; x = 0; }
	if (x + w > ANCHO) w = ANCHO - x;
	for (; a < b; a++) for (int i = 0; i < w; i++) l->px[a * ANCHO + x + i] = c;
}
static uint32_t raiz(uint32_t v)
{
	uint32_t r = 0, b = 1u << 30;
	while (b > v) b >>= 2;
	for (; b; b >>= 2) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; }
	return r;
}
/* Cobertura a distancia d (octavos de punto) de un borde que está en lim: 15 dentro, 0 fuera, con un punto de transición */
static int borde(int lim, int d) { const int k = (lim - d + 4) * 15 / 8; return k < 0 ? 0 : k > 15 ? 15 : k; }

void caja(lienzo_t *l, int x, int y, int w, int h, int r, color_t c, color_t bo)
{
	for (int j = 0; j < h; j++) {
		const int yy = y + j;
		if (yy < l->y0 || yy >= l->y0 + FRANJA) continue;
		const int dy = j < r ? r - j : j >= h - r ? j - (h - r) + 1 : 0;
		const int canto = j == 0 || j == h - 1;
		if (!dy) {
			rect(l, x, yy, w, 1, bo);
			if (!canto) rect(l, x + 1, yy, w - 2, 1, c);
			continue;
		}
		rect(l, x + r, yy, w - 2 * r, 1, canto ? bo : c);
		for (int i = 0; i < r; i++) {
			const int ax = 8 * (r - i) - 4, ay = 8 * dy - 4;
			const int d = (int)raiz((uint32_t)(ax * ax + ay * ay)), fuera = borde(8 * r, d);
			if (!fuera) continue;
			const color_t k = mezcla(c, bo, borde(8 * r - 8, d));
			punto(l, x + i, yy, k, fuera);
			punto(l, x + w - 1 - i, yy, k, fuera);
		}
	}
}
void aro(lienzo_t *l, int cx, int cy, int r, int grueso, color_t c)
{
	const int R = (r + 7) / 8 + 1;
	int y = (cy >> 3) - R, fin = (cy >> 3) + R;
	if (y < l->y0) y = l->y0;
	if (fin >= l->y0 + FRANJA) fin = l->y0 + FRANJA - 1;
	const int lim = r + 8, hueco = r - grueso - 8;
	for (; y <= fin; y++) for (int x = (cx >> 3) - R; x <= (cx >> 3) + R; x++) {
		const int dx = 8 * x + 4 - cx, dy = 8 * y + 4 - cy;
		const uint32_t d2 = (uint32_t)(dx * dx + dy * dy);
		if (d2 > (uint32_t)(lim * lim) || (hueco > 0 && d2 < (uint32_t)(hueco * hueco))) continue;
		const int d = (int)raiz(d2);
		int k = borde(r, d);
		if (grueso < r) k = k * (15 - borde(r - grueso, d)) / 15;
		if (k) punto(l, x, y, c, k);
	}
}
void linea(lienzo_t *l, int x0, int y0, int x1, int y1, int g, color_t c)
{
	const int m = g / 2 + 8;
	int ya = ((y0 < y1 ? y0 : y1) - m) >> 3, yb = ((y0 > y1 ? y0 : y1) + m) >> 3;
	const int xa = ((x0 < x1 ? x0 : x1) - m) >> 3, xb = ((x0 > x1 ? x0 : x1) + m) >> 3;
	if (ya < l->y0) ya = l->y0;
	if (yb >= l->y0 + FRANJA) yb = l->y0 + FRANJA - 1;
	const int vx = x1 - x0, vy = y1 - y0, L2 = vx * vx + vy * vy;           /* hasta 2560 octavos: cabe */
	for (int y = ya; y <= yb; y++) for (int x = xa; x <= xb; x++) {
		const int px = 8 * x + 4 - x0, py = 8 * y + 4 - y0;
		int t = L2 ? (int)((int64_t)(px * vx + py * vy) * 256 / L2) : 0;        /* el punto más cercano del segmento */
		t = t < 0 ? 0 : t > 256 ? 256 : t;
		const int ex = px - vx * t / 256, ey = py - vy * t / 256;
		const int k = borde(g / 2, (int)raiz((uint32_t)(ex * ex + ey * ey)));
		if (k) punto(l, x, y, c, k);
	}
}
static const glifo_t *glifo(const fuente_t *f, uint8_t c)
{
	int a = 0, b = f->n - 1;        /* las tablas van en orden de código */
	while (a <= b) {
		const int m = (a + b) / 2;
		if (f->g[m].c == c) return &f->g[m];
		if (f->g[m].c < c) a = m + 1; else b = m - 1;
	}
	return 0;
}
int texto_ancho(const fuente_t *f, const char *s)
{
	int w = 0;
	for (; *s; s++) { const glifo_t *g = glifo(f, (uint8_t)*s); if (g) w += g->av; }
	return w;
}
int texto(lienzo_t *l, const fuente_t *f, int x, int y, const char *s, color_t c)
{
	const int fuera = y >= l->y0 + FRANJA || y + f->alto <= l->y0;
	for (; *s; s++) {
		const glifo_t *g = glifo(f, (uint8_t)*s);
		if (!g) continue;
		for (int j = 0; !fuera && j < g->h; j++) {
			const int yy = y + g->y + j;
			if (yy < l->y0 || yy >= l->y0 + FRANJA) continue;
			const uint8_t *p = f->b + g->en + j * ((g->w + 1) / 2);
			for (int i = 0; i < g->w; i++) {
				const int k = i & 1 ? p[i / 2] & 15 : p[i / 2] >> 4;
				if (k) punto(l, x + g->x + i, yy, c, k);
			}
		}
		x += g->av;
	}
	return x;
}
void texto_c(lienzo_t *l, const fuente_t *f, int cx, int y, const char *s, color_t c) { texto(l, f, cx - texto_ancho(f, s) / 2, y, s, c); }
void texto_d(lienzo_t *l, const fuente_t *f, int dx, int y, const char *s, color_t c) { texto(l, f, dx - texto_ancho(f, s), y, s, c); }

uint32_t refrescar(refresco_t *r, dibuja_fn dibuja, const void *v, enviar_fn enviar, void *ctx)
{
	static color_t px[ANCHO * FRANJA];
	uint32_t bytes = 0;
	for (int f = 0; f < ALTO / FRANJA; f++) {
		lienzo_t l = { px, f * FRANJA };
		dibuja(&l, v);
		for (int k = 0; k < ANCHO / CASILLA; k++) {
			uint32_t h = 2166136261u;
			for (int j = 0; j < FRANJA; j++) for (int i = 0; i < CASILLA; i++) h = (h ^ px[j * ANCHO + k * CASILLA + i]) * 16777619u;
			if (r->valida && h == r->huella[f][k]) continue;
			r->huella[f][k] = h;
			enviar(k * CASILLA, f * FRANJA, CASILLA, FRANJA, px + k * CASILLA, ANCHO, ctx);
			bytes += CASILLA * FRANJA * 2;
		}
	}
	r->valida = 1;
	return bytes;
}
