/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "mdc.h"
#include <string.h>

uint16_t mdc_crc(const uint8_t *b, int n)
{
	uint16_t c = 0;
	while (n--) { c ^= *b++; for (int i = 0; i < 8; i++) c = c & 1 ? (uint16_t)(c >> 1 ^ 0x8408) : (uint16_t)(c >> 1); }
	return (uint16_t)~c;
}
static int bit_de(const uint8_t *d, int n) { return n < 0 ? 0 : d[n >> 3] >> (n & 7) & 1; }
void mdc_paridad(const uint8_t d[7], uint8_t p[7])
{
	memset(p, 0, 7);
	for (int n = 0; n < 56; n++) if (bit_de(d, n) ^ bit_de(d, n - 2) ^ bit_de(d, n - 5) ^ bit_de(d, n - 6)) p[n >> 3] |= (uint8_t)(1u << (n & 7));
}
void mdc_arma(const mdc_t *t, uint8_t b[14])
{
	b[0] = t->orden; b[1] = t->arg; b[2] = (uint8_t)(t->unidad >> 8); b[3] = (uint8_t)t->unidad;
	const uint16_t c = mdc_crc(b, 4);
	b[4] = (uint8_t)c; b[5] = (uint8_t)(c >> 8); b[6] = t->estado;
	mdc_paridad(b, b + 7);
}
void mdc_inicio(mdc_rx_t *r) { memset(r, 0, sizeof *r); }

/* El tono del último bit. MDC-1200 es MSK: en un bit, la fase gira 360° con 1200 Hz y 540° con 1800. Vista desde
 * 1500 Hz, un cuarto de vuelta atrás o adelante. Se baja el audio de 1500 Hz a cero, se promedia un ciclo y se mira
 * hacia dónde ha girado respecto de hace un bit. Devuelve 1 si era 1800 Hz */
static int tono(mdc_rx_t *r, int16_t x)
{
	static const int8_t c15[8] = { 64, 45, 0, -45, -64, -45, 0, 45 }, s15[8] = { 0, 45, 64, 45, 0, -45, -64, -45 };
	const int32_t v = x >> 4, ar = v * c15[r->k8], ai = -v * s15[r->k8];  /* 12 bits por 64 */
	r->sr += ar - r->pr[r->k8]; r->si += ai - r->pi[r->k8];
	r->pr[r->k8] = ar; r->pi[r->k8] = ai; r->k8 = (uint8_t)((r->k8 + 1) & 7);
	const int32_t yr = r->sr >> 6, yi = r->si >> 6, zr = r->yr[r->i], zi = r->yi[r->i];  /* 15 bits: el producto cabe */
	r->yr[r->i] = yr; r->yi[r->i] = yi;
	return yi * zr - yr * zi > 0;           /* la parte imaginaria de y · conj(z) */
}
static int unos(uint32_t v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
static bool bit_nuevo(mdc_rx_t *r, int k, int t, mdc_t *o)
{
	__typeof__(r->f[0]) *f = &r->f[k];
	f->suma ^= (uint8_t)t;                  /* deshace la suma de cada bit con el anterior */
	const int bit = f->suma & 1;
	if (f->n) {                             /* dentro de una trama: el bit k del aire es el (k mod 16) · 7 + k / 16 */
		const int q = 112 - f->n, d = (q % 16) * 7 + q / 16;
		if (bit ^ f->neg) f->b[d >> 3] |= (uint8_t)(1u << (d & 7));
		if (--f->n) return false;
		const uint16_t c = mdc_crc(f->b, 4);
		if (f->b[4] != (uint8_t)c || f->b[5] != c >> 8 || (r->sordo && !memcmp(r->ultima, f->b, 6))) return false;
		memcpy(r->ultima, f->b, 6); r->sordo = 255;     /* los otros relojes la sacan igual: una vez basta */
		o->orden = f->b[0]; o->arg = f->b[1]; o->unidad = (uint16_t)(f->b[2] << 8 | f->b[3]); o->estado = f->b[6];
		return true;
	}
	f->alto = (f->alto << 1 | f->bajo >> 31) & 0xFFu; f->bajo = f->bajo << 1 | (uint32_t)bit;
	const int e = unos(f->alto ^ 0x07u) + unos(f->bajo ^ 0x092A446Fu);     /* la sincronía: 07 09 2A 44 6F */
	if (e <= 2 || e >= 38) { f->neg = e >= 38; f->n = 112; memset(f->b, 0, sizeof f->b); }     /* negada: el arranque de la suma iba al revés */
	return false;
}
bool mdc_muestra(mdc_rx_t *r, int16_t x, mdc_t *o)
{
	bool hay = false;
	const int t = tono(r, x), cambia = t != r->antes;
	r->i = (uint8_t)((r->i + 1) % 10);
	if (r->sordo) r->sordo--;
	r->antes = (uint8_t)t;
	for (int k = 0; k < MDC_FASES; k++) {
		__typeof__(r->f[0]) *f = &r->f[k];
		if (!f->n) { if (r->i == 2 * k && bit_nuevo(r, k, t, o)) hay = true; if (f->n) f->falta = 10; continue; }   /* buscando: su reloj fijo */
		/* en una trama: el tono cambia a mitad de camino entre dos bits; si no, el reloj se corrige una muestra */
		if (cambia && f->falta != 5) f->falta = (uint8_t)(f->falta > 5 ? f->falta - 1 : f->falta + 1);
		if (--f->falta) continue;
		f->falta = 10;
		if (bit_nuevo(r, k, t, o)) hay = true;
	}
	return hay;
}
