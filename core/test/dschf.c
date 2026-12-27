/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Pruebas de dschf.c (DSC de onda media y corta): llamadas hechas aquí, en USB a 8 kHz, con ruido, con los tonos al
 * revés, con el reloj del emisor desviado y con otro centro. Con DSCHF_GRAB=carpeta lee además las grabaciones *.raw
 * (s16le, mono, 8 kHz) que haya y dice qué llamadas salen: las de sigidwiki no van al repositorio. */
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dsc.h"
#include "dschf.h"

static int fails, n;
static void V(const char *what, int ok) { n++; if (!ok) { printf("FALLO %s\n", what); fails++; } }
static int put_mmsi(uint8_t *s, int k, const char *m) { for (int i = 0; i < 4; i++) s[k++] = (uint8_t)((m[2 * i] - '0') * 10 + m[2 * i + 1] - '0'); s[k++] = (uint8_t)((m[8] - '0') * 10); return k; }
static int ecc(uint8_t *s, int k) { int x = 0; for (int i = 1; i < k; i++) x ^= s[i]; s[k++] = (uint8_t)x; return k; }
static int alerta(uint8_t *s)          /* socorro de 224123456, hundiéndose, 36 31N 006 17W a las 10:42, luego BLU */
{
	int k = 0; s[k++] = 112; s[k++] = 112; k = put_mmsi(s, k, "224123456"); s[k++] = 105;
	s[k++] = 1 * 10 + 3; s[k++] = 6 * 10 + 3; s[k++] = 1 * 10 + 0; s[k++] = 0 * 10 + 6; s[k++] = 1 * 10 + 7;     /* 1 36 31 006 17 */
	s[k++] = 10; s[k++] = 42; s[k++] = 109; s[k++] = 127; return ecc(s, k);
}
static int prueba(uint8_t *s)          /* llamada individual de seguridad: prueba de 224987650 a la costera 002241078, con acuse */
{
	int k = 0; s[k++] = 120; s[k++] = 120; k = put_mmsi(s, k, "002241078"); s[k++] = 108; k = put_mmsi(s, k, "224987650");
	s[k++] = 118; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 117; return ecc(s, k);
}
static int aire(const uint8_t *msg, int k, uint8_t *bits)       /* puntos, DX y RX entrelazados (M.493) */
{
	int dx[64], rx[64], nd = 0, nr = 0, nb = 0;
	for (int i = 0; i < 6; i++) dx[nd++] = 125;
	for (int i = 0; i < k; i++) dx[nd++] = msg[i];
	dx[nd++] = msg[k - 2]; dx[nd++] = msg[k - 2];
	for (int i = 111; i >= 104; i--) rx[nr++] = i;
	for (int i = 0; i < k; i++) rx[nr++] = msg[i];
	for (int i = 0; i < 200; i++) bits[nb++] = (uint8_t)(i % 2 == 0);
	for (int i = 0; i < nd; i++) for (int t = 0; t < 2; t++) {
		if (t && i >= nr) continue;
		int w = dsc_codeword(t ? rx[i] : dx[i]); for (int b = 9; b >= 0; b--) bits[nb++] = (uint8_t)((w >> b) & 1);
	}
	return nb;
}
static unsigned rnd = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rnd = rnd * 1103515245u + 12345u; s += (rnd >> 8 & 0xFFFF) / 65536.0; } return s - 6; }
/* en USB: el 1 (Y) en centro - 85 Hz y el 0 (B) en centro + 85; al revés, cambiados. sigma: ruido en veces la amplitud */
static void envia(const uint8_t *msg, int k, int centro, int al_reves, double sigma, double ppm)
{
	static uint8_t bits[6000]; static int16_t pcm[600000];
	int nb = aire(msg, k, bits), ns = 0;
	double spb = 8000.0 / (100.0 * (1 + ppm * 1e-6)), ph = 0;
	for (int i = 0; i < 4000; i++) pcm[ns++] = (int16_t)(sigma * 6000 * gauss());
	for (int s = 0; s < (int)(nb * spb); s++) {
		int b = bits[(int)(s / spb)];
		ph += 2 * M_PI * ((b ^ al_reves) ? centro - 85.0 : centro + 85.0) / 8000;
		double v = 6000 * (sin(ph) + sigma * gauss());
		pcm[ns++] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
	}
	for (int i = 0; i < 4000; i++) pcm[ns++] = (int16_t)(sigma * 6000 * gauss());
	for (int i = 0; i < ns; i += 160) dschf_muestras(pcm + i, ns - i < 160 ? ns - i : 160);
}
static int sale(const uint8_t *msg, int k, int centro, int al_reves, double sigma, double ppm, uint32_t s)
{
	ndsc = 0; dschf_stats = (dschf_stats_t){ 0, 0, 0 }; dsc_tick_s(s); dschf_segundo(s); dschf_inicio(centro);
	envia(msg, k, centro, al_reves, sigma, ppm);
	dsc_call_t c; dsc_parse(msg, k, &c);
	return ndsc == 1 && dsc_list[0].c.self == c.self && dsc_list[0].c.fmt == c.fmt && dsc_list[0].c.cat == c.cat;
}
static void grabaciones(const char *dir)
{
	DIR *d = opendir(dir); struct dirent *e; char p[512];
	if (!d) { printf("sin carpeta %s\n", dir); return; }
	while ((e = readdir(d))) {
		size_t l = strlen(e->d_name);
		if (l < 5 || strcmp(e->d_name + l - 4, ".raw")) continue;
		snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
		FILE *f = fopen(p, "rb"); if (!f) continue;
		static int16_t x[400000]; size_t m = fread(x, 2, sizeof x / 2, f); fclose(f);
		double pw[600]; int fa = 0;                     /* el centro: entre los dos tonos más fuertes (Goertzel cada 5 Hz) */
		for (int j = 0; j < 600; j++) {
			double w = 2 * M_PI * (300 + 5 * j) / 8000, k2 = 2 * cos(w), s1 = 0, s2 = 0;
			for (size_t i = 0; i < m; i++) { double s0 = x[i] + k2 * s1 - s2; s2 = s1; s1 = s0; }
			pw[j] = s1 * s1 + s2 * s2 - k2 * s1 * s2;
			if (pw[j] > pw[fa]) fa = j;
		}
		int fb = -1;
		for (int j = 0; j < 600; j++) { int d = abs(j - fa); if (d >= 26 && d <= 42 && (fb < 0 || pw[j] > pw[fb])) fb = j; }
		const int centro = 300 + 5 * (fa + fb) / 2;
		ndsc = 0; dschf_stats = (dschf_stats_t){ 0, 0, 0 }; dschf_inicio(centro); dschf_muestras(x, (int)m);
		if (!ndsc) { printf("%s: nada con el centro en %d Hz\n", e->d_name, centro); continue; }
		const dsc_call_t *c = &dsc_list[0].c;
		printf("%s: centro de los tonos %d Hz%s · formato %d · categoría %d · de %09u a %09u · tc1 %d\n", e->d_name, centro,
		       dschf_stats.al_reves ? " · tonos al revés" : "", c->fmt, c->cat, c->self, c->addr, c->tc1);
	}
	closedir(d);
}
int main(void)
{
	uint8_t a[64], p[64]; int ka = alerta(a), kp = prueba(p);
	dsc_call_t c;
	V("la alerta hecha aquí es buena", dsc_parse(a, ka, &c) && c.fmt == DSC_FMT_DISTRESS && c.self == 224123456u && c.has_pos);
	V("la prueba hecha aquí es buena", dsc_parse(p, kp, &c) && c.fmt == DSC_FMT_INDIV && c.cat == DSC_CAT_SAFETY && c.addr == 2241078u);
	V("limpia, en 1700 Hz", sale(a, ka, 1700, 0, 0.0, 0, 100) && dschf_stats.llamadas == 1 && !dschf_stats.al_reves);
	V("una sola vez (no la da la otra polaridad)", ndsc == 1 && dsc_list[0].count == 1);
	V("con los tonos al revés", sale(a, ka, 1700, 1, 0.0, 0, 200) && dschf_stats.al_reves == 1);
	V("la individual de seguridad", sale(p, kp, 1700, 0, 0.3, 0, 300));
	V("con ruido 0,8 (señal y ruido iguales en 4 kHz: unos 14 dB en 170 Hz)", sale(a, ka, 1700, 0, 0.8, 0, 400));
	V("al revés y con ruido", sale(p, kp, 1700, 1, 0.8, 0, 500) && dschf_stats.al_reves == 1);
	V("emisor 100 ppm rápido", sale(a, ka, 1700, 0, 0.3, 100, 600));
	V("emisor 100 ppm lento", sale(a, ka, 1700, 0, 0.3, -100, 700));
	V("con el centro en 1000 Hz", sale(p, kp, 1000, 0, 0.3, 0, 800));
	int buenas = 0;
	for (int i = 0; i < 10; i++) buenas += sale(a, ka, 1700, i & 1, 1.6, 0, 900 + 10 * i);
	printf("con ruido 1,6: %d de 10\n", buenas);
	V("con ruido 1,6 salen al menos 9 de 10", buenas >= 9);
	ndsc = 0; dschf_stats = (dschf_stats_t){ 0, 0, 0 }; dschf_inicio(1700);
	{ static int16_t z[80000]; for (int i = 0; i < 80000; i++) z[i] = (int16_t)(6000 * gauss()); dschf_muestras(z, 80000); }
	V("solo ruido: ninguna llamada", ndsc == 0);
	V("las frecuencias de socorro", dschf_hz[0] == 2187500u && dschf_hz[5] == 16804500u && dschf_dial(2187500u) == 2185800u);
	const char *g = getenv("DSCHF_GRAB");
	if (g) grabaciones(g);
	printf("dschf: %d comprobaciones, %d fallos\n", n, fails);
	return fails != 0;
}
