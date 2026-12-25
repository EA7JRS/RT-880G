/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El radial de un VOR sintético, hecho en coma flotante según el Anexo 10: 30 % de 30 Hz, 30 % de subportadora,
 * 10 % de identificación en Morse a 1020 Hz y voz */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analog.h"
#include "vor.h"
uint32_t board_ticks(void) { return 0; }
static int n, mal;
#define V(c, ...) do { n++; if (!(c)) { mal++; printf("FALLO %d %s: ", __LINE__, #c); printf(__VA_ARGS__); puts(""); } } while (0)
typedef struct { double rad, ruido, reloj, amp, m30, m99, voz, ident, corte, bajo, dc, desv; } caso_t;
static const caso_t NORMAL = { 0, 0, 0, 8000, .3, .3, 0, .1, 0, 0, 0, 480 };
static double azar(void) { double s = 0; for (int i = 0; i < 12; i++) s += rand() / (double)RAND_MAX; return s - 6; }
static int16_t ultimo[VOR_FS * 40];
static int nul;
static void emite(caso_t c, double seg)         /* corte: paso alto de un polo, Hz; bajo: paso bajo; reloj: error de la radio */
{
	static const char *mo = "=== ===   = ===   = === =                         ";      /* MAR */
	const double fs = VOR_FS * (1 + c.reloj), w = 2 * M_PI * 30;
	double vz = 0, lp = 0;
	const double t0 = 1.234;
	nul = 0;
	for (int i = 0; i < seg * fs; i++) {
		const double t = t0 + i / fs;
		double ph;
		const double var = cos(w * t - c.rad * M_PI / 180);
		ph = 2 * M_PI * 9960 * t + c.desv / 30 * sin(w * t);
		vz = .97 * vz + .1 * azar();
		double s = c.dc + c.amp * (c.m30 * var + c.m99 * cos(ph) + c.ident * (mo[(int)(t / .12) % 50] == '=') * sin(2 * M_PI * 1020 * t) + c.voz * vz * cos(2 * M_PI * 900 * t)) + c.ruido * azar();
		if (c.bajo) { lp += (1 - exp(-2 * M_PI * c.bajo / fs)) * (s - lp); s = lp; }
		if (c.corte) { static double hp; if (!i) hp = 0; hp += (1 - exp(-2 * M_PI * c.corte / fs)) * (s - hp); s -= hp; }
		const int16_t q = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
		if (nul < (int)(sizeof ultimo / 2)) ultimo[nul++] = q;
	}
	vor_inicio();
	for (int i = 0; i < nul;) { int k = 1 + rand() % 200; if (k > nul - i) k = nul - i; vor_muestras(ultimo + i, k, an_samples); i += k; }
}
static double err(double rad) { double e = vor.radial10 / 10. - rad; while (e > 180) e -= 360; while (e < -180) e += 360; return fabs(e); }
int main(void)
{
	double peor = 0;
	for (int r = 0; r < 360; r += 3) { caso_t c = NORMAL; c.rad = r + .5; emite(c, 1.6); V(vor.estado == VOR_BIEN && err(c.rad) < .3, "%d -> %d", r, vor.radial10); if (err(c.rad) > peor) peor = err(c.rad); }
	printf("radial: error máximo %.2f grados en 120 radiales\n", peor);
	V(abs(vor.nivel30 - 2400) < 60 && abs(vor.nivel9960 - 2400) < 120, "niveles %d %d", vor.nivel30, vor.nivel9960);
	V(vor_al() == (vor.radial10 + 1800) % 3600, "al");
	/* reloj de la radio, desviación y continua */
	for (int k = -30; k <= 30; k += 5) { caso_t c = NORMAL; c.rad = 213; c.reloj = k / 1000.; emite(c, 2.2); V(vor.estado == VOR_BIEN && err(213) < 1, "reloj %d por mil -> %d, %d", k, vor.radial10, vor.estado); }
	{ caso_t c = NORMAL; c.rad = 77; c.dc = 9000; emite(c, 3); V(err(77) < .3, "continua %d", vor.radial10); }
	{ caso_t c = NORMAL; c.rad = 77; c.voz = .4; emite(c, 3); V(err(77) < 1.5, "voz %d", vor.radial10); }
	for (int a = 60; a <= 40000; a *= 3) { caso_t c = NORMAL; c.rad = 300; c.amp = a * 3; if (c.amp > 40000) c.amp = 40000; emite(c, 2.2); V(vor.estado == VOR_BIEN && err(300) < 2, "amplitud %d -> %d %d", a, vor.radial10, vor.estado); }
	/* ruido: o acierta, o no lo da */
	for (int ru = 500; ru <= 64000; ru *= 2) {
		int bien = 0, malo = 0;
		for (int k = 0; k < 20; k++) { caso_t c = NORMAL; c.amp = 6000; c.ruido = ru; c.rad = rand() % 360; emite(c, 2.2); if (vor.estado == VOR_BIEN) { if (err(c.rad) < 5) bien++; else malo++; } }
		printf("ruido %5d (señal de 1800): %2d de 20 bien, %d mal\n", ru, bien, malo);
		V(!malo, "ruido %d", ru); if (ru <= 2000) V(bien == 20, "ruido %d: %d", ru, bien);
	}
	/* solo ruido, silencio, voz, y un tono de 30 Hz sin subportadora */
	for (int k = 0; k < 60; k++) { caso_t c = NORMAL; c.m30 = c.m99 = c.ident = 0; c.ruido = 200 * k; if (k & 1) c.voz = .5; emite(c, 2.2); V(vor.radial10 < 0, "de la nada sale %d", vor.radial10); }
	{ caso_t c = NORMAL; c.m99 = 0; emite(c, 2.2); V(vor.estado == VOR_SIN_9960 && vor_al() == -1, "%d", vor.estado); }
	{ caso_t c = NORMAL; c.m30 = 0; emite(c, 2.2); V(vor.radial10 < 0, "%d", vor.estado); }
	{ caso_t c = NORMAL; c.desv = 0; emite(c, 2.2); V(vor.estado == VOR_SIN_9960, "%d", vor.estado); }
	/* audio de altavoz: sin agudos ni graves no hay radial, y lo dice */
	{ caso_t c = NORMAL; c.bajo = 300; emite(c, 2.2); V(vor.estado == VOR_SIN_9960 && vor.radial10 < 0, "%d", vor.estado); }
	{ caso_t c = NORMAL; c.corte = 600; emite(c, 2.2); V(vor.estado == VOR_SIN_30, "%d %d %d", vor.estado, vor.nivel30, vor.nivel9960); }
	/* un condensador gira los 30 Hz: el ajuste lo quita en cualquier radial */
	{ caso_t c = NORMAL; c.corte = 5; c.rad = 10; emite(c, 2.2); const int g = vor.radial10 - 100; printf("con un corte de 5 Hz, %.1f grados de más antes de ajustar\n", (g > 1800 ? g - 3600 : g < -1800 ? g + 3600 : g) / 10.);
	  vor_ajuste(g); for (int r = 0; r < 360; r += 40) { c.rad = r; emite(c, 2.2); V(err(r) < .4, "ajuste %d -> %d", r, vor.radial10); } vor_ajuste(0); }
	/* la identificación, con el decodificador de CW que ya hay: de 24 a 8 kHz */
	{ caso_t c = NORMAL; c.rad = 123; c.ruido = 300; an_samples(ultimo, 1); an_cw_pitch(1020); an_clear(); emite(c, 30); V(err(123) < .3, "%d", vor.radial10);
	  printf("identificación oída: %s\n", an_heard.cw); V(strstr(an_heard.cw, "MAR"), "%s", an_heard.cw); }
	/* basura a todo volumen: sin desbordes */
	vor_inicio();
	for (int i = 0; i < 10000; i++) { int16_t r[64]; for (int j = 0; j < 64; j++) r[j] = (int16_t)(i & 512 ? (rand() & 1 ? 32767 : -32768) : rand() - (1 << 30)); vor_muestras(r, 64, an_samples); V(vor.radial10 < 3600, "%d", vor.radial10); }
	printf("VOR: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
