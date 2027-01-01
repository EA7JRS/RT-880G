/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "vfo.h"
#include "canal_aire.h"
#include <string.h>

_Static_assert(sizeof ((lado_t *)0)->por_banda / sizeof(canal_t) >= 23, "una entrada por banda");

static canal_t de_banda(int b)
{
	canal_t c;
	memset(&c, 0, sizeof c);
	c.hz = banda(b)->inicio; c.modo = banda(b)->modo; c.paso = banda(b)->paso & 0x3FFFFu;
	return c;
}
canal_t *vfo_ahora(vfo_t *v) { return &v->l[v->activo].c; }

void vfo_inicio(vfo_t *v, const memoria_t *mem, uint16_t n)
{
	memset(v, 0, sizeof *v);
	v->mem = mem; v->n_mem = n;
	v->l[0].c = de_banda(banda_de(145500000u));
	v->l[1].c = de_banda(banda_de(433500000u));
}
static void guardar(lado_t *l)
{
	const int b = banda_de(l->c.hz);
	if (!l->mr && b >= 0) l->por_banda[b] = l->c;
}
void vfo_a_guardar(const vfo_t *v, vfo_guardado_t *g)
{
	memset(g, 0, sizeof *g);
	memcpy(g->l, v->l, sizeof g->l);
	g->activo = v->activo;
}
static int bueno(const canal_t *c) { return c->modo < N_MODOS && modo_vale(c->hz, (modo_t)c->modo) && c->paso && c->paso <= 100000u && c->fino <= 10000u && c->estrecho < 2 && c->tono <= 2541 && c->desplaza > -100000000 && c->desplaza < 100000000; }
void vfo_recupera(vfo_t *v, const vfo_guardado_t *g)
{
	for (int i = 0; i < 2; i++) {
		const lado_t *a = &g->l[i];
		lado_t *l = &v->l[i];
		const canal_t *c = a->mr == 1 ? &a->vfo : &a->c;
		if (bueno(c)) l->c = *c;
		for (int b = 0; b < n_bandas; b++) if (bueno(&a->por_banda[b]) && banda_de(a->por_banda[b].hz) == b) l->por_banda[b] = a->por_banda[b];
		if (a->mr == 1 && a->mem < v->n_mem) { l->vfo = l->c; l->mr = 1; l->mem = a->mem; l->c = v->mem[a->mem].c; }
	}
	v->activo = g->activo == 1;
}
/* Modo que valga en esa frecuencia: el que había, si vale; si no, el de la banda. Desplazamiento y tono no cruzan de banda. */
int vfo_poner(vfo_t *v, uint32_t hz)
{
	lado_t *l = &v->l[v->activo];
	const int de = banda_de(l->c.hz), a = banda_de(hz);
	uint8_t m = l->c.modo;
	if (a >= 0 && a != de) m = banda(a)->modo;
	if (!modo_vale(hz, (modo_t)m)) {
		static const uint8_t orden[] = { M_FM, M_AM, M_WFM };
		unsigned i = 0;
		while (i < sizeof orden && !modo_vale(hz, (modo_t)orden[i])) i++;
		if (i == sizeof orden) return 0;
		m = orden[i];
	}
	guardar(l);
	l->mr = 0;
	if (a != de) { l->c.desplaza = 0; l->c.tono = 0; if (a >= 0) l->c.paso = banda(a)->paso & 0x3FFFFu; }
	l->c.hz = hz; l->c.modo = m;
	return 1;
}
int vfo_fino(const canal_t *c) { return c->modo == M_LSB || c->modo == M_USB || c->modo == M_CW; }
uint32_t vfo_paso(const canal_t *c)
{
	if (vfo_fino(c)) return c->fino ? c->fino * 10u : PASO_FINO;
	return c->paso ? c->paso : 12500u;
}
void vfo_paso_poner(canal_t *c, uint32_t hz)
{
	if (vfo_fino(c)) c->fino = hz / 10u & 0x3FFFu; else c->paso = hz & 0x3FFFFu;
}
void vfo_girar(vfo_t *v, int pasos)
{
	lado_t *l = &v->l[v->activo];
	if (l->mr) {
		if (!v->n_mem) return;
		l->mem = (uint16_t)((((int)l->mem + pasos) % v->n_mem + v->n_mem) % v->n_mem);
		l->c = v->mem[l->mem].c;
		return;
	}
	uint32_t p = vfo_paso(&l->c);
	if (p == PASO_833) {            /* de canal en canal, en AM de la banda aérea; en lo demás ese paso no quiere decir nada */
		if (l->c.modo == M_AM && aire_banda(l->c.hz)) { l->c.hz = aire_canal(l->c.hz, pasos); return; }
		p = 12500u;
	}
	const int b = banda_de(l->c.hz);
	const uint32_t base = b >= 0 ? banda(b)->de : 0;
	/* sobre la rejilla del paso, contada desde el principio de la banda; en los bordes da la vuelta */
	int64_t k = (int64_t)((l->c.hz - base) / p);
	if (pasos < 0 && (l->c.hz - base) % p) k++;
	int64_t hz = (int64_t)base + (k + pasos) * (int64_t)p;
	if (b >= 0) {
		const uint32_t ult = base + (banda(b)->a - base) / p * p;
		if (hz > ult) hz = base; else if (hz < base) hz = ult;
	}
	if (hz > 0 && hz <= 1000000000 && modo_vale((uint32_t)hz, (modo_t)l->c.modo)) l->c.hz = (uint32_t)hz;
}
void vfo_banda(vfo_t *v, int dir)
{
	lado_t *l = &v->l[v->activo];
	int b = banda_de(l->c.hz);
	if (b < 0) {            /* fuera de las bandas: la primera que haya en esa dirección */
		b = dir > 0 ? n_bandas - 1 : 0;
		for (int i = 0; i < n_bandas; i++) if (banda(i)->de > l->c.hz) { b = dir > 0 ? (i + n_bandas - 1) % n_bandas : i; break; }
	}
	guardar(l);
	l->mr = 0;
	do b = ((b + dir) % n_bandas + n_bandas) % n_bandas; while (!banda(b)->a);     /* las que no hay en esta región se saltan */
	l->c = l->por_banda[b].hz && banda_de(l->por_banda[b].hz) == b ? l->por_banda[b] : de_banda(b);
}
int vfo_modo_poner(vfo_t *v, modo_t m)
{
	canal_t *c = vfo_ahora(v);
	if (!modo_vale(c->hz, m)) return 0;
	c->modo = (uint8_t)m;
	return 1;
}
void vfo_modo(vfo_t *v, int dir)
{
	int m = vfo_ahora(v)->modo;
	for (int i = 0; i < N_MODOS; i++) { m = (m + (dir < 0 ? N_MODOS - 1 : 1)) % N_MODOS; if (vfo_modo_poner(v, (modo_t)m)) return; }
}
void vfo_mr(vfo_t *v)
{
	lado_t *l = &v->l[v->activo];
	if (l->mr) { l->mr = 0; l->c = l->vfo; return; }
	if (!v->n_mem) return;
	guardar(l);
	l->vfo = l->c; l->mr = 1;
	if (l->mem >= v->n_mem) l->mem = 0;
	l->c = v->mem[l->mem].c;
}
void vfo_cambiar(vfo_t *v) { v->activo ^= 1; v->n_tecleo = 0; v->tecleo[0] = 0; }

static int leer(const char *t, uint32_t *hz)    /* "145.5" -> 145500000; más de 10 Hz de detalle, no */
{
	uint32_t mhz = 0, frac = 0, esc = 1000000u;
	int punto = 0, cifras = 0;
	for (; *t; t++) {
		if (*t == '.') { if (punto) return 0; punto = 1; continue; }
		cifras++;
		if (!punto) { mhz = mhz * 10 + (uint32_t)(*t - '0'); if (mhz > 1000) return 0; }
		else { esc /= 10; if (!esc) return 0; frac += (uint32_t)(*t - '0') * esc; }
	}
	*hz = mhz * 1000000u + frac;
	return cifras > 0;
}
int vfo_tecla(vfo_t *v, char t)
{
	char *b = v->tecleo;
	uint32_t hz;
	if (t == 'X') { v->n_tecleo = 0; b[0] = 0; return 0; }
	if (t == '<') { if (v->n_tecleo) b[--v->n_tecleo] = 0; return 0; }
	if ((t >= '0' && t <= '9') || t == '.') {
		const int punto = strchr(b, '.') != 0;
		if (v->n_tecleo >= sizeof v->tecleo - 1 || (t == '.' && punto)) return 0;
		b[v->n_tecleo++] = t; b[v->n_tecleo] = 0;
		if (punto || t == '.' || v->n_tecleo < 6) return 0;
		hz = 0;                 /* seis cifras sin punto: MHz de tres y kHz de tres */
		for (int i = 0; i < 6; i++) hz = hz * 10 + (uint32_t)(b[i] - '0');
		hz *= 1000u;
	} else if (t == 'E') {
		if (!v->n_tecleo) return 0;
		if (!leer(b, &hz)) { v->n_tecleo = 0; b[0] = 0; return -1; }
	} else return 0;
	v->n_tecleo = 0; b[0] = 0;
	return vfo_poner(v, hz) ? 1 : -1;
}
uint32_t vfo_tx_hz(const canal_t *c) { return (uint32_t)((int64_t)c->hz + c->desplaza); }
uint32_t vfo_ancho(const canal_t *c) { return c->hz < 30000000u ? 6000u : c->estrecho ? 8000u : 12000u; }
void vfo_texto(uint32_t hz, char o[12])
{
	const uint32_t cien = hz / 100u;        /* se ven los cientos de Hz; el resto se corta */
	uint32_t mhz = cien / 10000u, f = cien % 10000u;
	char t[5]; int n = 0, k = 0;
	do t[n++] = (char)('0' + mhz % 10); while ((mhz /= 10) && n < 5);
	while (n) o[k++] = t[--n];
	o[k++] = '.';
	for (uint32_t d = 1000; d; d /= 10) o[k++] = (char)('0' + f / d % 10);
	o[k] = 0;
}
nav_t nav_de(const canal_t *c) { return c->modo == M_AM ? nav_en(c->hz) : NAV_NO; }
