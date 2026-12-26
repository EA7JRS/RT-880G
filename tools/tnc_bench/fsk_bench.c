/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El módem FSK de la radio (4800 y 9600, G3RUH) contra otros programas, con archivos de audio en crudo (s16le, mono):
 *   fsk_bench tx 9600 "EA7JRS-7>APZ880:>prueba" salida.raw [fec]   lo que la radio daría al modulador (48 000 muestras/s; a 4800,
 *                                                                  24 000). fec: 0 AX.25, 1 a 3 FX.25 16 / 32 / 64, 4 IL2P+CRC
 *   fsk_bench rx entrada.raw                                 lo que la radio lee de ese audio (cinco muestras por bit)
 * Para cruzarlo con Dire Wolf: atest -B 9600 con lo de tx, y gen_packets -B 9600 -r 48000 hacia rx. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax25.h"
#include "modem.h"

int main(int argc, char **argv)
{
	static int16_t x[4096];
	uint8_t f[AX25_MAX];
	char t[700];
	if ((argc == 5 || argc == 6) && !strcmp(argv[1], "tx")) {
		const modem_t md = atoi(argv[2]) == 9600 ? MD_FSK9600 : MD_FSK4800;
		const int n = ax25_from_tnc2(argv[3], f, (int)sizeof f);
		FILE *o = fopen(argv[4], "wb");
		int k, total = 0;
		if (!n || !o || !modem_tx_pon(md, f, n, argc == 6 ? atoi(argv[5]) : FEC_AX25)) { fprintf(stderr, "no se puede\n"); return 1; }
		memset(x, 0, sizeof x); fwrite(x, 2, 2400, o);
		while ((k = modem_tx_muestras(x, 4096)) > 0) { fwrite(x, 2, (size_t)k, o); total += k; }
		memset(x, 0, sizeof x); fwrite(x, 2, 2400, o);
		fclose(o);
		printf("%d muestras a %u por segundo, desviación nominal %u Hz\n", total, (unsigned)modem_tx_hz(md), (unsigned)modem_tx_desvio(md));
		return 0;
	}
	if (argc == 3 && !strcmp(argv[1], "rx")) {
		FILE *i = fopen(argv[2], "rb");
		int k, tramas = 0;
		if (!i) { fprintf(stderr, "no se abre %s\n", argv[2]); return 1; }
		modem_reinicia();
		while ((k = (int)fread(x, 2, 480, i)) > 0) {
			modem_audio(DEC_APRS96, x, k);
			while ((k = modem_saca(f, (int)sizeof f)) > 0) { if (ax25_to_tnc2(f, k, t, (int)sizeof t)) puts(t); tramas++; }
		}
		fclose(i);
		fprintf(stderr, "%d tramas\n", tramas);
		return 0;
	}
	fprintf(stderr, "uso: fsk_bench tx 4800|9600 \"TNC2\" salida.raw [fec] | fsk_bench rx entrada.raw\n");
	return 2;
}
