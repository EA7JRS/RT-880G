/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La identificación de un VOR: con ruido, con voz, con el tono desviado, y lo que no debe inventarse.
 * La relación señal a ruido es la del tono frente al ruido en 2,7 kHz. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analog.h"
#include "vorid.h"
uint32_t board_ticks(void) { return 0; }
static int n, mal;
#define V(c, ...) do { n++; if (!(c)) { mal++; printf("FALLO %d %s: ", __LINE__, #c); printf(__VA_ARGS__); puts(""); } } while (0)
static const char *const mo[26] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
static const char *const ids[] = { "JRZ", "VJF", "MGA", "SVL", "BLN", "AMR", "RES", "HIJ", "TEST", "IZ", "IJRZ", "QQY" };
#define NI 12
static uint32_t az = 1;
static double azar(void) { double s = 0; for (int i = 0; i < 12; i++) { az = az * 1664525u + 1013904223u; s += az / 4294967296.; } return s - 6; }
typedef struct { const char *id; double ppm, cada, seg, snr, hz, voz, fijo; int viejo; } caso_t;       /* snr 99: sin ruido; id 0: sin identificación */
static uint8_t llave[8000 * 130];
static int emite(caso_t c)
{
	const int N = (int)(c.seg * 8000);
	const double A = 1500, sg = c.snr > 90 ? 0 : A / sqrt(2) / pow(10, c.snr / 20) / sqrt(2700 / 4000.), dot = 1.2 / c.ppm * 8000;
	double b1 = 0, b2 = 0;
	int16_t b[80];
	memset(llave, 0, sizeof llave);
	for (double t = 8000. * (1 + (az >> 8) % 5); c.id && t < N; t += c.cada * 8000) {
		double u = t;
		for (const char *q = c.id; *q; q++) { for (const char *m = mo[*q - 'A']; *m; m++) { const double l = *m == '-' ? 3 * dot : dot; for (int i = (int)u; i < u + l && i < N; i++) llave[i] = 1; u += l + dot; } u += 2 * dot; }
	}
	if (c.viejo) { memset(&an_heard, 0, sizeof an_heard); an_clear(); an_samples(b, 0); an_cw_pitch(1020); } else vorid_inicio();
	for (int i = 0; i < N; i++) {
		double x = (llave[i] || c.fijo) * A * sin(2 * M_PI * c.hz * i / 8000) + sg * azar();
		if (c.voz) { const double e = sin(2 * M_PI * 2.1 * i / 8000) * sin(2 * M_PI * .37 * i / 8000 + 1); b1 = .55 * b1 + .45 * azar(); b2 = .8 * b2 + .2 * b1; x += c.voz * A * 6 * (e > 0 ? e : 0) * (b1 - b2); }
		b[i % 80] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
		if (i % 80 == 79) { if (c.viejo) an_samples(b, 80); else vorid_muestras(b, 80); }
	}
	return N;
}
int main(void)
{
	const caso_t NORMAL = { "JRZ", 7, 9, 60, 99, 1020, 0, 0, 0 };
	/* limpia: a la primera pasada; segura a la segunda */
	for (int i = 0; i < NI; i++) for (double w = 5.6; w < 13; w += 1.2) {
		caso_t c = NORMAL; c.id = ids[i]; c.ppm = w; c.cada = 12; c.seg = 17; emite(c); V(!strcmp(vorid.id, c.id) && vorid.estado >= VID_LEIDO, "%s a %.1f -> %s", c.id, w, vorid.id);
		c.seg = 34; emite(c); V(!strcmp(vorid.id, c.id) && vorid.estado == VID_SEGURO && fabs(vorid.ppm - w) <= 1.1, "%s a %.1f -> %s, %d", c.id, w, vorid.id, vorid.ppm);
	}
	for (int f = 960; f <= 1080; f += 20) { caso_t c = NORMAL; c.hz = f; emite(c); V(!strcmp(vorid.id, "JRZ") && abs(vorid.desvio + 1020 - f) <= 20, "%d Hz -> %s, %d", f, vorid.id, vorid.desvio); }
	/* en ruido, 60 s, y el decodificador de CW general al lado */
	puts("bien de 24 en 60 s, a 7 palabras por minuto:   vorid   analog.c de WAVE-X+");
	for (int snr = 6; snr >= -18; snr -= 3) {
		int b = 0, v = 0, m = 0;
		for (int k = 0; k < 24; k++) {
			caso_t c = NORMAL; c.id = ids[k % 10]; c.cada = 7.5 + k % 5 * .55; c.snr = snr; c.hz = 1000 + k * 2;
			emite(c); if (vorid.estado == VID_SEGURO) { if (!strcmp(vorid.id, c.id)) b++; else m++; }
			c.viejo = 1; emite(c); v += strstr(an_heard.cw, c.id) != 0;
		}
		printf("  %3d dB %38d %8d\n", snr, b, v);
		V(!m, "%d dB: %d mal", snr, m); if (snr >= -9) V(b >= 23, "%d dB: %d", snr, b);
	}
	/* voz por encima, y a ratos */
	{ int b = 0; for (int k = 0; k < 12; k++) { caso_t c = NORMAL; c.id = ids[k % 10]; c.snr = 10; c.voz = .5; emite(c); b += vorid.estado == VID_SEGURO && !strcmp(vorid.id, c.id); V(vorid.estado != VID_SEGURO || !strcmp(vorid.id, c.id), "voz: %s por %s", vorid.id, c.id); } printf("con voz encima: %d de 12\n", b); V(b >= 9, "%d", b); }
	/* lo que no es una identificación: ruido, voz, tono fijo, silencio. Dos horas en total */
	int leidas = 0, seguras = 0;
	for (int k = 0; k < 60; k++) {
		caso_t c = NORMAL; c.id = 0; c.seg = 120; c.snr = k % 3 ? 0 : 12;
		if (k % 4 == 1) c.voz = 1; if (k % 4 == 2) { c.fijo = 1; } if (k % 4 == 3) { c.voz = .3; c.snr = -6; }
		emite(c); if (vorid.estado == VID_SEGURO) printf("  falsa: caso %d snr %.0f voz %.1f fijo %.0f -> %s %d veces\n", k % 4, c.snr, c.voz, c.fijo, vorid.id, vorid.veces); leidas += vorid.n != 0; seguras += vorid.estado == VID_SEGURO;
	}
	printf("sin identificación, dos horas de ruido, voz y tono fijo: %d ratos con alguna lectura suelta, %d falsas seguras\n", leidas, seguras);
	V(!seguras, "%d", seguras);
	/* cambia de emisora: la vieja se olvida al cabo de un minuto sin oírla */
	{ caso_t c = NORMAL; emite(c); V(vorid.estado == VID_SEGURO, "%d", vorid.estado); int16_t z[80] = { 0 }; for (int i = 0; i < 100 * 95; i++) vorid_muestras(z, 80); V(vorid.estado == VID_NADA, "%d %d", vorid.estado, vorid.hace_s); }
	/* a todo volumen */
	{ int16_t z[80]; vorid_inicio(); for (int i = 0; i < 100 * 40; i++) { for (int j = 0; j < 80; j++) z[j] = (int16_t)(i & 32 ? 32767 * (((i * 80 + j) * 1020 / 4000) & 1 ? 1 : -1) : -32768); vorid_muestras(z, 80); } }
	printf("identificación: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
