// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Banco de pruebas APRS 1200: audio s16le mono 48 kHz -> demodulador FSK de referencia -> aprs-core (ax25_rx_bit2).
// Imita a un modem de un solo decisor, como el CMX868: entrega un bit por simbolo, sin varias ramas en paralelo.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ax25.h"
#define FS 48000
#define SPB 40
#define NT 121
static long frames, fixedn;
static void cb(const uint8_t *f, int len, int kind, int fixed, void *c)
{
	(void)kind; char s[1024];
	if (ax25_to_tnc2(f, len, s, sizeof s) <= 0) return;
	frames++; if (fixed) fixedn++;
	if (c) printf("%s\n", s);
}
int main(int argc, char **argv)
{
	if (argc < 2) { fprintf(stderr, "uso: tnc_bench audio.raw [preenfasis 0..1] [ruido rms] [lista]\n"); return 2; }
	double pre = argc > 2 ? atof(argv[2]) : 0, noise = argc > 3 ? atof(argv[3]) : 0; int list = argc > 4;
	FILE *fp = fopen(argv[1], "rb"); if (!fp) { perror(argv[1]); return 1; }
	static ax25_rx_t r; static ax25_fec_t fec; ax25_rx_init(&r, &fec, cb, list ? &r : 0);
	double h[NT], bp[NT] = {0}; int p = 0;				// paso-banda 900-2500 Hz (Hamming)
	for (int i = 0; i < NT; i++) {
		int k = i - NT / 2; double w = 0.54 - 0.46 * cos(2 * M_PI * i / (NT - 1));
		double a = k ? (sin(2 * M_PI * 2500 * k / FS) - sin(2 * M_PI * 900 * k / FS)) / (M_PI * k) : 2.0 * (2500 - 900) / FS;
		h[i] = a * w;
	}
	double mi[SPB] = {0}, mq[SPB] = {0}, si[SPB] = {0}, sq[SPB] = {0}, MI = 0, MQ = 0, SI = 0, SQ = 0;
	double last = 0, pll = 0; int q = 0, prev = 0; long n = 0; short buf[4096]; size_t m;
	srand(1);
	while ((m = fread(buf, 2, 4096, fp)) > 0) for (size_t i = 0; i < m; i++, n++) {
		double x = buf[i];
		if (noise > 0) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); x += noise * sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
		double e = x - pre * last; last = x;
		bp[p] = e; double y = 0; for (int k = 0, j = p; k < NT; k++) { y += h[k] * bp[j]; if (--j < 0) j = NT - 1; }
		if (++p == NT) p = 0;
		double a = 2 * M_PI * 1200 * (n % FS) / FS, b = 2 * M_PI * 2200 * (n % FS) / FS;
		MI -= mi[q]; MQ -= mq[q]; SI -= si[q]; SQ -= sq[q];
		mi[q] = y * cos(a); mq[q] = y * sin(a); si[q] = y * cos(b); sq[q] = y * sin(b);
		MI += mi[q]; MQ += mq[q]; SI += si[q]; SQ += sq[q]; if (++q == SPB) q = 0;
		int tone = MI * MI + MQ * MQ > SI * SI + SQ * SQ;	// 1 = marca
		pll += 1.0 / SPB;
		if (tone != prev) { double err = pll - 0.5; pll -= err * 0.25; prev = tone; }	// transicion a mitad entre muestreos
		if (pll >= 1) { pll -= 1; ax25_rx_bit(&r, tone); }
	}
	fprintf(stderr, "%s: %ld tramas (%ld con bit corregido)\n", argv[1], frames, fixedn);
	return 0;
}
