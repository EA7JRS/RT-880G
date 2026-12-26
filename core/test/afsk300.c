/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Prueba del APRS de 300 bd (core/src/afsk300.c) con audio hecho a propósito: tonos de 1600 y 1800 Hz a 8000 muestras
 * por segundo, limpio y con ruido gaussiano, también antes y después de la trama. Con esta misma prueba, el receptor que
 * tenía WAVE-X+ (afsk.c, commit d38c600) lee 6 de 40 con ruido 0,2 y ninguna con 0,3, y ninguna con el reloj de audio un 0,5 % rápido. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "afsk300.h"
#include "ax25.h"

static int van, fallos;
#define V(c, ...) do { van++; if (!(c)) { fallos++; printf("FALLA (línea %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint8_t oida[400]; static int n_oida, tramas, arregladas;
static void oye(const uint8_t *f, int len, int corregida) { memcpy(oida, f, (size_t)len); n_oida = len; tramas++; if (corregida) arregladas++; }

static int16_t audio[400000]; static int na;
static int bit_de(const uint8_t *b, int i) { return b[i >> 3] >> (7 - (i & 7)) & 1; }
/* ruido gaussiano de valor eficaz 1, con su propio generador: lo mismo en cualquier máquina */
static uint64_t sem;
static double uni(void) { sem ^= sem << 13; sem ^= sem >> 7; sem ^= sem << 17; return (double)(sem >> 11) / 9007199254740992.0; }
static double azar(void) { return sqrt(-2 * log(uni() + 1e-300)) * cos(2 * M_PI * uni()); }
static int16_t corta(double v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }
/* ruido: su valor eficaz, en veces la amplitud del tono (0,35 son 6 dB de señal sobre ruido en los 4 kHz del audio);
 * reloj: muestras por segundo de verdad (8000 = exacto). Hay ruido también antes y después, como en onda corta */
static void emite(const uint8_t *bits, int nb, double ruido, int semilla, double reloj, double nivel)
{
	double ph = 0, t = 0;
	sem = 88172645463325252ull ^ (uint64_t)semilla * 2654435761u;
	for (int i = 0; i < 4000; i++) audio[na++] = corta(ruido * nivel * azar());
	for (int i = 0; i < nb; i++) {
		const double f = bit_de(bits, i) ? 1600.0 : 1800.0;
		t += reloj / 300.0;
		while (t >= 1.0) { ph += 2 * M_PI * f / reloj; audio[na++] = corta(sin(ph) * nivel + ruido * nivel * azar()); t -= 1.0; }
	}
	for (int i = 0; i < 800; i++) audio[na++] = corta(ruido * nivel * azar());
}
static void recibe(void) { for (int i = 0; i < na; i += 256) afsk300_muestras(audio + i, na - i < 256 ? na - i : 256); }

int main(void)
{
	static uint8_t f[400], bits[2000];
	const int n = ax25_from_tnc2("EA7JRS-9>APZWVX,WIDE1-1:!3630.50N/00612.25W>HF 300bd APRS", f, sizeof f);
	const int nb = ax25_tx_bits(f, n, FEC_AX25, 16, bits, sizeof bits);
	V(n > 0 && nb > 0, "la trama de prueba");

	/* limpia y con algo de ruido */
	for (int p = 0; p < 2; p++) {
		na = 0; emite(bits, nb, p ? 0.1 : 0, 123 + p, 8000, 8000);
		afsk300_inicio(oye); tramas = 0; recibe();
		V(tramas == 1 && n_oida == n && !memcmp(oida, f, (size_t)n), "300 bd %s: %d tramas", p ? "con ruido" : "limpia", tramas);
	}
	/* a cualquier nivel de audio razonable */
	for (int k = 0; k < 5; k++) {
		const double nivel = 500.0 * (1 << k) * 1.5;
		na = 0; emite(bits, nb, 0.1, 5 + k, 8000, nivel);
		afsk300_inicio(oye); tramas = 0; recibe();
		V(tramas == 1 && !memcmp(oida, f, (size_t)n), "nivel %.0f: %d tramas", nivel, tramas);
	}
	/* la emisora, hasta 40 Hz fuera de frecuencia (los tonos corridos, la velocidad no) */
	for (int k = -2; k <= 2; k++) {
		static uint8_t b2[2000]; int ok = 0;
		for (int s = 0; s < 10; s++) {
			double ph = 0, t = 0; na = 0; sem = 77 + (uint64_t)s;
			for (int i = 0; i < 2000; i++) audio[na++] = corta(800 * azar());
			memcpy(b2, bits, sizeof b2);
			for (int i = 0; i < nb; i++) { const double fq = (bit_de(b2, i) ? 1600.0 : 1800.0) + 20 * k; t += 8000 / 300.0; while (t >= 1.0) { ph += 2 * M_PI * fq / 8000; audio[na++] = corta(sin(ph) * 8000 + 800 * azar()); t -= 1.0; } }
			for (int i = 0; i < 800; i++) audio[na++] = corta(800 * azar());
			afsk300_inicio(oye); tramas = 0; recibe();
			ok += tramas == 1 && !memcmp(oida, f, (size_t)n);
		}
		V(ok >= 9, "%+d Hz fuera de frecuencia: %d de 10", 20 * k, ok);
	}
	/* el reloj de audio de la radio puede irse: aguanta un 1 % (para más, reloj_audio) */
	printf("  reloj    leídas de 40 (ruido 0,1)\n");
	for (int k = -3; k <= 3; k++) {
		int ok = 0;
		for (int s = 0; s < 40; s++) {
			na = 0; emite(bits, nb, 0.1, 400 + 40 * k + s, 8000 * (1 + k / 200.0), 8000);
			afsk300_inicio(oye); tramas = 0; recibe();
			ok += tramas == 1 && !memcmp(oida, f, (size_t)n);
		}
		printf("  %+4.1f %%   %d\n", k / 2.0, ok);
		if (k >= -2 && k <= 2) V(ok >= (k == -2 || k == 2 ? 32 : 39), "reloj %+.1f %%: %d de 40", k / 2.0, ok);
	}
	/* varias seguidas, y ocupado: sí durante la trama, no un rato después ni con ruido solo */
	na = 0; for (int k = 0; k < 3; k++) emite(bits, nb, 0.1, 60 + k, 8000, 8000);
	afsk300_inicio(oye); tramas = 0;
	int en_medio = 0;
	for (int i = 0; i < na; i += 256) { afsk300_muestras(audio + i, na - i < 256 ? na - i : 256); if (i > na / 6 && i < na / 4) en_medio |= afsk300_ocupado(); }
	V(tramas == 3, "tres seguidas: %d", tramas);
	V(en_medio, "ocupado mientras entra");
	{ static int16_t z[256]; for (int i = 0; i < 12; i++) afsk300_muestras(z, 256); }       /* 0,38 s callado */
	V(!afsk300_ocupado(), "libre 0,4 s después");
	na = 0; sem = 9; for (int i = 0; i < 320000; i++) audio[na++] = corta(3000 * azar());
	afsk300_inicio(oye); tramas = 0;
	int ocupado = 0;
	for (int i = 0; i < na; i += 256) { afsk300_muestras(audio + i, 256); ocupado += afsk300_ocupado(); }
	V(tramas == 0, "40 s de ruido solo: %d tramas", tramas);
	V(ocupado < 40, "40 s de ruido solo: ocupado %d bloques de 1250", ocupado);

	/* con ruido creciente: cuántas de 40, y ninguna que no sea la emitida */
	printf("  ruido   leídas de 40   arregladas\n");
	int falsas = 0, a03 = 0, a05 = 0;
	for (int r = 2; r <= 9; r++) {
		int leidas = 0; arregladas = 0;
		for (int s = 0; s < 40; s++) {
			na = 0; emite(bits, nb, r / 10.0, 1000 + 40 * r + s, 8000, 8000);
			afsk300_inicio(oye); tramas = 0; recibe();
			if (tramas && n_oida == n && !memcmp(oida, f, (size_t)n)) leidas++; else if (tramas) falsas++;
		}
		printf("  %4.1f    %6d        %6d\n", r / 10.0, leidas, arregladas);
		if (r == 3) a03 = leidas;
		if (r == 5) a05 = leidas;
	}
	V(a03 >= 38, "ruido 0,3: %d de 40", a03);
	V(a05 >= 34, "ruido 0,5: %d de 40", a05);
	V(!falsas, "tramas que no son la emitida: %d", falsas);

	printf("afsk300: %d comprobaciones, %d fallos\n", van, fallos);
	return fallos != 0;
}
