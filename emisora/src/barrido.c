/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "barrido.h"
#include <string.h>

const uint32_t bar_paso[BAR_VANOS] = { 1000, 2000, 5000, 10000, 20000, 40000 };
const char *const bar_nombre[BAR_VANOS] = { "50 kHz", "100 kHz", "250 kHz", "500 kHz", "1 MHz", "2 MHz" };

/* Lo que alcanza el BK4819 (bandas.c): de 18 a 620 MHz y de 840 a 1000 MHz. La ventana entera ha de caber. */
#define DESDE 18000000u
#define HASTA 1000000000u
static uint32_t dentro(const barrido_t *b, int64_t hz)
{
	const int64_t medio = (int64_t)(BAR_N / 2) * bar_paso[b->vano];
	return (uint32_t)(hz < DESDE + medio ? DESDE + medio : hz > HASTA - medio ? HASTA - medio : hz);
}
uint32_t barrido_hz(const barrido_t *b, int i) { return (uint32_t)((int64_t)b->centro + (int64_t)(i - BAR_N / 2) * bar_paso[b->vano]); }
int barrido_dbm(const barrido_t *b, int i) { return i >= 0 && i < BAR_N && b->ahora[i] ? b->ahora[i] - 200 : -200; }

barrido_t barrido_mem;
static void canales(barrido_t *b, const memoria_t *mem, int n)
{
	const uint32_t paso = bar_paso[b->vano], lo = barrido_hz(b, 0);
	memset(b->canal, 0, sizeof b->canal);
	for (int k = 0; k < n && k < 255; k++) {
		const uint32_t hz = mem[k].c.hz;
		if (hz + paso / 2 < lo) continue;
		const uint32_t i = (hz + paso / 2 - lo) / paso;
		if (i < BAR_N && !b->canal[i]) b->canal[i] = (uint8_t)(k + 1);
	}
}
void barrido_centra(barrido_t *b, uint32_t hz, const memoria_t *mem, int n)
{
	b->centro = dentro(b, hz);
	b->i = 0; b->hay = 0; b->pasadas = 0; b->n_agua = 0; b->arriba = 0; b->ref = -1; b->pausa = b->oye = 0; b->ruido = -125;
	memset(b->nuevo, 0, sizeof b->nuevo); memset(b->ahora, 0, sizeof b->ahora); memset(b->pico, 0, sizeof b->pico);
	canales(b, mem, n);
}
void barrido_abre(barrido_t *b, uint32_t hz, const memoria_t *mem, int n)
{
	if (b->vano >= BAR_VANOS) b->vano = 2;
	b->marca = BAR_N / 2;
	barrido_centra(b, hz, mem, n);
}
int barrido_vano(barrido_t *b, int dir, const memoria_t *mem, int n)
{
	const int v = b->vano + dir;
	const uint32_t hz = barrido_hz(b, b->marca);
	if (v < 0 || v >= BAR_VANOS) return 0;
	b->vano = (uint8_t)v; b->marca = BAR_N / 2;
	barrido_centra(b, hz, mem, n);
	return 1;
}
void barrido_mueve(barrido_t *b, int dir, const memoria_t *mem, int n)
{
	barrido_centra(b, dentro(b, (int64_t)b->centro + (int64_t)dir * (BAR_N / 4) * (int64_t)bar_paso[b->vano]), mem, n);
}

int barrido_pide(const barrido_t *b, uint32_t *hz)
{
	if (b->pausa || b->oye) return 0;
	*hz = barrido_hz(b, b->i);
	return 1;
}
static void agua_pon(uint8_t *f, int i, int v) { if (i & 1) f[i >> 1] = (uint8_t)((f[i >> 1] & 15) | v << 4); else f[i >> 1] = (uint8_t)((f[i >> 1] & 0xF0) | v); }
int barrido_tono(const barrido_t *b, int fila, int i)
{
	if (fila < 0 || fila >= b->n_agua || i < 0 || i >= BAR_N) return 0;
	const uint8_t *f = b->agua[(b->arriba + fila) % BAR_FILAS];
	return i & 1 ? f[i >> 1] >> 4 : f[i >> 1] & 15;
}
static void pasada(barrido_t *b)
{
	uint8_t s[BAR_N];
	int n = 0;
	for (int i = 0; i < BAR_N; i++) {
		const uint8_t v = b->ahora[i] = b->nuevo[i];
		if (v > b->pico[i]) b->pico[i] = v;
		else if (!b->max && b->pico[i] > v && b->pico[i]) b->pico[i]--;        /* baja 1 dB por pasada */
		if (!v) continue;
		int j = n++;                                                            /* ordenadas, para la mediana */
		while (j > 0 && s[j - 1] > v) { s[j] = s[j - 1]; j--; }
		s[j] = v;
	}
	if (n) { const int med = s[n / 2] - 200; b->ruido = (int16_t)(b->hay ? (3 * b->ruido + med) / 4 : med); }
	b->hay = 1;
	b->arriba = (uint8_t)((b->arriba + BAR_FILAS - 1) % BAR_FILAS);
	for (int i = 0; i < BAR_N; i++) {
		int v = b->ahora[i] ? (b->ahora[i] - 200 - b->ruido + 5) * (BAR_TONOS - 1) / BAR_VENTANA : 0;
		agua_pon(b->agua[b->arriba], i, v < 0 ? 0 : v > BAR_TONOS - 1 ? BAR_TONOS - 1 : v);
	}
	if (b->n_agua < BAR_FILAS) b->n_agua++;
	if (b->pasadas < 0xFFFF) b->pasadas++;
}
int barrido_nivel(barrido_t *b, uint32_t hz, int dbm)
{
	if (b->pausa || b->oye || hz != barrido_hz(b, b->i)) return 0;          /* de otra frecuencia: llegó tarde */
	b->nuevo[b->i] = (uint8_t)(dbm <= -200 ? 0 : dbm > 55 ? 255 : dbm + 200);      /* -200: ahí no se puede medir */
	if (++b->i < BAR_N) return 0;
	b->i = 0;
	pasada(b);
	return 1;
}
int barrido_senal(const barrido_t *b, int i)
{
	if (i < 0 || i >= BAR_N || !b->hay || !b->ahora[i]) return 0;
	const int d = b->ahora[i];
	if (d - 200 < b->ruido + 10) return 0;
	return (i == 0 || d >= b->ahora[i - 1]) && (i == BAR_N - 1 || d > b->ahora[i + 1]);
}
int barrido_salta(barrido_t *b, int dir)
{
	for (int k = 1; k < BAR_N; k++) {
		const int i = (b->marca + (dir > 0 ? k : BAR_N - k)) % BAR_N;
		if (barrido_senal(b, i)) { b->marca = (uint8_t)i; return 1; }
	}
	return 0;
}
void barrido_borra_picos(barrido_t *b) { memcpy(b->pico, b->ahora, sizeof b->pico); }
