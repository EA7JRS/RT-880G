/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "acars.h"
#include <string.h>

#define MAXB 244                /* de tras SOH al CRC incluido: 12 de cabecera, STX, 220 de texto, ETX y 2 */
#define PASO (uint32_t)(1800.0 / ACARS_FS * 4294967296.0)
#define BIT 805306368           /* un bit: 3/4 de vuelta de 1800 Hz; aquí la vuelta es 2^30 */
#define GANA 300000             /* lo que corrige la fase cada bit, y su ritmo (medido: core/test/acars.c) */
#define GANB 2000
#define DFMAX 1500000           /* lo que puede ir fuera el reloj: 4 Hz de 1800, un 0,2 % */
#define TOMAS (ACARS_FS / 1200 + 2)     /* muestras del filtro: dos bits y un poco */

static const int8_t seno[65] = { 0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, 49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88, 90,
	92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127 };
static int sen(uint32_t f)      /* f: una vuelta, 2^32 */
{
	const uint32_t i = f >> 24; const int k = (int)(i & 63u);
	switch (i >> 6) { case 0: return seno[k]; case 1: return seno[64 - k]; case 2: return -seno[k]; default: return -seno[64 - k]; }
}
static int cose(uint32_t f) { return sen(f + 0x40000000u); }

acars_cuenta_t acars_cuenta;
/* Dos lectores iguales. Antes de cada bloque va un rato de tono seguido de 2400 Hz, y con él solo el enganche tiene dos
 * sitios donde quedarse: el bueno y otro a medio bit. Mientras suena ese tono, el segundo lector se pone a medio bit del
 * primero, y así uno de los dos entra siempre bien. Si leen los dos el mismo bloque, sale una vez */
typedef struct {
	uint32_t fase; int32_t reloj, df;
	uint8_t s;
	uint32_t reg; uint8_t nb, estado, al_reves; uint16_t n;
	uint8_t b[MAXB];
} lector_t;
static struct { lector_t l[2]; int16_t x[TOMAS]; uint8_t p; acars_t m; uint8_t hay; uint16_t ult_crc; uint32_t t, ult_t; } d;
enum { BUSCA, TEXTO, CRC1, CRC2 };

static uint16_t crc(uint16_t c, uint8_t v) { c ^= v; for (int i = 0; i < 8; i++) c = (uint16_t)(c & 1 ? c >> 1 ^ 0x8408 : c >> 1); return c; }
static uint16_t crc_de(const uint8_t *b, int n) { uint16_t c = 0; for (int i = 0; i < n; i++) c = crc(c, b[i]); return c; }
static int impar(uint8_t v) { v ^= (uint8_t)(v >> 4); v ^= (uint8_t)(v >> 2); v ^= (uint8_t)(v >> 1); return v & 1; }

/* bytes con la paridad mal: una o dos, con un bit tocado cada uno. El CRC decide */
static int arregla(uint8_t *b, int n)
{
	int mal[2], k = 0;
	if (!crc_de(b, n)) return 0;
	for (int i = 0; i < n - 2; i++) if (!impar(b[i])) { if (k == 2) return -1; mal[k++] = i; }
	if (!k) {               /* la paridad cuadra: el fallo estaría en el propio CRC */
		for (int i = 0; i < 16; i++) { b[n - 2 + i / 8] ^= (uint8_t)(1 << i % 8); if (!crc_de(b, n)) return 1; b[n - 2 + i / 8] ^= (uint8_t)(1 << i % 8); }
		return -1;
	}
	int total = 1; for (int j = 0; j < k; j++) total *= 8;
	/* el CRC es lineal: se junta el cambio que hace cada bit y se busca la suma que lo deja en cero */
	uint16_t dif[2][8];
	const uint16_t c0 = crc_de(b, n);
	for (int j = 0; j < k; j++) for (int t = 0; t < 8; t++) { uint16_t c = crc(0, (uint8_t)(1 << t)); for (int i = mal[j] + 1; i < n; i++) c = crc(c, 0); dif[j][t] = c; }
	for (int t = 0; t < total; t++) {
		uint16_t c = c0;
		for (int j = 0, r = t; j < k; j++, r /= 8) c ^= dif[j][r % 8];
		if (c) continue;
		for (int j = 0, r = t; j < k; j++, r /= 8) b[mal[j]] ^= (uint8_t)(1 << r % 8);
		return k;
	}
	return -1;
}
int acars_lee(const uint8_t *orig, int n, acars_t *m)
{
	uint8_t b[MAXB]; memset(m, 0, sizeof *m);
	if (n < 15 || n > MAXB) return 0;
	memcpy(b, orig, (size_t)n);
	const int ar = arregla(b, n); if (ar < 0) return 0;
	for (int i = 0; i < n - 2; i++) b[i] &= 0x7F;
	m->arreglados = (uint8_t)ar;
	m->modo = (char)b[0];
	int k = 0; for (int i = 1; i < 8; i++) if (b[i] != '.' && k < 7) { if (b[i] < 0x20 || b[i] > 0x7E) return 0; m->matricula[k++] = (char)b[i]; }
	m->acuse = b[8] == 0x15 ? 0 : (char)b[8];
	m->etiqueta[0] = (char)b[9]; m->etiqueta[1] = b[10] == 0x7F ? 'd' : (char)b[10];
	m->bloque = b[11] ? (char)b[11] : ' ';
	m->sigue = b[n - 3] == 0x17;
	m->de_tierra = !(m->bloque >= '0' && m->bloque <= '9');
	if (b[12] != 0x02) return 1;            /* sin texto */
	int i = 13; const int fin = n - 3;
	if (!m->de_tierra && fin - i >= 10) { memcpy(m->numero, b + i, 4); memcpy(m->vuelo, b + i + 4, 6); i += 10; }
	for (; i < fin && m->n < ACARS_TEXTO; i++) {
		if (b[i] == '\r') continue;
		m->texto[m->n++] = (char)(b[i] == '\n' ? '\n' : b[i] < 0x20 || b[i] == 0x7F ? '.' : b[i]);
	}
	return 1;
}
static void acaba(const lector_t *l)
{
	const uint16_t c = crc_de(l->b, l->n - 2);
	static uint32_t malo_t;
	if (c == d.ult_crc && d.t - d.ult_t < ACARS_FS / 20) return;    /* el otro lector acaba de dar este mismo */
	acars_t m;
	if (!acars_lee(l->b, l->n, &m)) { if (d.t - d.ult_t >= ACARS_FS / 20 && d.t - malo_t >= ACARS_FS / 20) { acars_cuenta.bloques++; malo_t = d.t; } return; }
	if (d.t - malo_t >= ACARS_FS / 20) acars_cuenta.bloques++;
	d.ult_crc = c; d.ult_t = d.t; d.m = m;
	acars_cuenta.buenos++; if (d.m.arreglados) acars_cuenta.arreglados++;
	d.hay = 1;
}
static void un_bit(lector_t *l, int v)
{
	l->reg = l->reg >> 1 | (v ? 0x800000u : 0);
	if (l->estado == BUSCA) {        /* SYN SYN SOH, con un bit mal como mucho; con la señal al revés salen negados */
		const uint32_t e = (l->reg ^ 0x011616u) & 0xFFFFFFu, r = e ^ 0xFFFFFFu;
		if (!(e & (e - 1))) l->estado = TEXTO; else if (!(r & (r - 1))) { l->al_reves ^= 1; l->reg ^= 0xFFFFFFu; l->estado = TEXTO; }
		l->nb = 0; l->n = 0;
		return;
	}
	if (++l->nb < 8) return;
	l->nb = 0;
	const uint8_t c = (uint8_t)(l->reg >> 16);
	switch (l->estado) {
	case TEXTO:
		l->b[l->n++] = c;
		if (l->n > 12 && (c == 0x83 || c == 0x97)) l->estado = CRC1;
		else if (l->n >= MAXB - 2) l->estado = BUSCA;
		else if (l->n == 12) { int mal = 0; for (int i = 0; i < 12; i++) mal += !impar(l->b[i]); if (mal > 3) l->estado = BUSCA; }
		break;
	case CRC1: l->b[l->n++] = c; l->estado = CRC2; break;
	default: l->b[l->n++] = c; l->estado = BUSCA; acaba(l); break;
	}
}
int acars_saca(acars_t *m) { if (!d.hay) return 0; d.hay = 0; *m = d.m; return 1; }
void acars_inicio(void) { memset(&d, 0, sizeof d); memset(&acars_cuenta, 0, sizeof acars_cuenta); }
int acars_ocupado(void) { return d.l[0].estado >= TEXTO || d.l[1].estado >= TEXTO; }
static void muestra(lector_t *l)
{
	const uint32_t p = PASO + (uint32_t)l->df;
	const int32_t pr = (int32_t)(p >> 2);
	l->fase += p; l->reloj += pr;
	if (l->reloj < BIT - pr / 2) return;
	l->reloj -= BIT;         /* entre -p/2 y +p/2: lo que falta o sobra hasta el instante del bit */
	/* el oscilador por las últimas muestras, con un filtro de medio coseno de dos bits centrado un bit atrás */
	int32_t vi = 0, vq = 0;
	for (int t = 0; t < TOMAS; t++) {
		const int32_t lejos = (int32_t)(((int64_t)l->reloj - (int64_t)t * pr + BIT) * 4 / 3);   /* hasta el centro: un bit, un cuarto de vuelta */
		if (lejos >= 0x40000000 || lejos <= -0x40000000) continue;
		const uint32_t f = l->fase - (uint32_t)t * p;
		const int32_t v = d.x[(d.p + TOMAS - t) % TOMAS] * cose((uint32_t)lejos) >> 7;
		vi += v * cose(f); vq -= v * sen(f);
	}
	vi >>= 6; vq >>= 6;
	const int32_t mi = vi < 0 ? -vi : vi, mq = vq < 0 ? -vq : vq, mag = mi > mq ? mi + (mq * 3 >> 3) : mq + (mi * 3 >> 3);
	const int32_t dato = l->s & 1 ? vi : vq, otro = l->s & 1 ? vq : vi;
	int v = dato >= 0;
	int32_t err = mag > 64 ? (int32_t)((int64_t)(v ? otro : -otro) * 256 / mag) : 0;
	if (!(l->s & 1)) err = -err;
	if (!((l->s + 1) & 2)) v = !v;          /* la portadora gira 270 grados por bit: el signo va a pares */
	l->s++;
	un_bit(l, v ^ l->al_reves);
	l->fase += (uint32_t)(err * GANA); l->reloj += err * (GANA / 4);
	l->df += err * GANB; if (l->df > DFMAX) l->df = DFMAX; else if (l->df < -DFMAX) l->df = -DFMAX;
}
#define MEDIO 0x60000000u               /* medio bit: 135 grados de 1800 Hz */
void acars_muestras(const int16_t *x, int n)
{
	for (int k = 0; k < n; k++) {
		d.t++;
		d.p = (uint8_t)((d.p + 1) % TOMAS); d.x[d.p] = x[k];
		muestra(&d.l[0]); muestra(&d.l[1]);
		const lector_t *a = &d.l[0]; lector_t *b = &d.l[1];
		if (a->estado != BUSCA || b->estado != BUSCA || (a->reg != 0 && a->reg != 0xFFFFFFu)) continue;
		const uint32_t reg = b->reg;
		*b = *a; b->reg = reg; b->fase += MEDIO; b->reloj += (int32_t)(MEDIO >> 2);
		if (b->reloj >= BIT) { b->reloj -= BIT; b->s++; }
	}
}
const char *acars_que(const char *e)     /* las que se ven a menudo; el resto, sin nombre */
{
	static const struct { char e[3]; const char *q; } tabla[] = { { "_d", "ACK" }, { "Q0", "LINK TEST" }, { "SQ", "GROUND ID" }, { "H1", "AIRCRAFT SYSTEMS" }, { "5Z", "AIRLINE" }, { "RA", "AIRLINE" }, { "C1", "CREW PRINTER" },
		{ "QA", "OUT" }, { "QB", "OFF" }, { "QC", "ON" }, { "QD", "IN" }, { "A9", "ATIS" }, { "B9", "ATIS REQUEST" }, { "A3", "DEPARTURE CLEARANCE" }, { "B3", "CLEARANCE REQUEST" }, { "15", "POSITION" }, { "16", "POSITION" }, { "54", "VOICE CONTACT" } };
	for (unsigned i = 0; i < sizeof tabla / sizeof tabla[0]; i++) if (!strcmp(tabla[i].e, e)) return tabla[i].q;
	return "";
}
