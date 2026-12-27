/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El receptor FSK 4800 de WAVE-X+ (DM-32, fsk48.c, copia en core/wavexplus): audio s16le mono a 24 kHz -> tramas TNC2,
 * una por línea. Para comparar la DM-32 con la radio (cmp4800.py). */
#include <stdio.h>
#include <stdlib.h>
#include "fsk48.h"
#include "ax25.h"
static ax25_fec_t fec;
static void cb(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{ char t[1024]; (void)kind; (void)fixed; (void)ctx; if (ax25_to_tnc2(f, len, t, sizeof t) > 0) puts(t); }
int main(int argc, char **argv)
{
	FILE *e = fopen(argv[1], "rb"); int16_t x[1024]; size_t n;
	fsk48_rx_start(&fec, cb, 0);
	while ((n = fread(x, 2, 1024, e)) > 0) fsk48_samples(x, (int)n);
	return 0;
}
