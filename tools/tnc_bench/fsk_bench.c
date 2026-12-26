/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El módem FSK de la radio (4800 y 9600, G3RUH) contra otros programas, con archivos de audio en crudo (s16le, mono):
 *   fsk_bench tx 9600 "EA7JRS-7>APZ880:>prueba" salida.raw [fec]   lo que la radio daría al modulador (48 000 muestras/s; a 4800,
 *                                                                  24 000). fec: 0 AX.25, 1 a 3 FX.25 16 / 32 / 64, 4 IL2P+CRC
 *   fsk_bench txl 9600 tramas.txt salida.raw [fec]           lo mismo con muchas tramas (TNC2, una por línea)
 *   fsk_bench rx entrada.raw [4800]                          lo que la radio lee de ese audio (cinco muestras por bit; sin más, a 9600)
 * Para cruzarlo con Dire Wolf: atest -B 9600 con lo de tx, y gen_packets -B 9600 -r 48000 hacia rx. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "afsk12.h"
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
	if ((argc == 5 || argc == 6) && !strcmp(argv[1], "txl")) {     /* muchas: una por línea, con 0,1 s entre ellas */
		const modem_t md = atoi(argv[2]) == 9600 ? MD_FSK9600 : MD_FSK4800;
		FILE *l = fopen(argv[3], "r"), *o = fopen(argv[4], "wb");
		int k, van = 0;
		if (!l || !o) { fprintf(stderr, "no se abre\n"); return 1; }
		while (fgets(t, (int)sizeof t, l)) {
			t[strcspn(t, "\r\n")] = 0;
			const int n = ax25_from_tnc2(t, f, (int)sizeof f);
			if (!n || !modem_tx_pon(md, f, n, argc == 6 ? atoi(argv[5]) : FEC_AX25)) continue;
			while ((k = modem_tx_muestras(x, 4096)) > 0) fwrite(x, 2, (size_t)k, o);
			memset(x, 0, sizeof x); for (int j = 0; j < 10; j++) fwrite(x, 2, (size_t)(modem_tx_hz(md) / 100), o);
			van++;
		}
		fclose(o); fclose(l);
		fprintf(stderr, "%d tramas\n", van);
		return 0;
	}
	if ((argc == 3 || argc == 4) && !strcmp(argv[1], "rx")) {
		const dec_t dec = argc == 4 && atoi(argv[3]) == 4800 ? DEC_APRS48 : DEC_APRS96;
		FILE *i = fopen(argv[2], "rb");
		int k, tramas = 0;
		if (!i) { fprintf(stderr, "no se abre %s\n", argv[2]); return 1; }
		modem_reinicia();
		while ((k = (int)fread(x, 2, 480, i)) > 0) {
			modem_audio(dec, x, k);
			while ((k = modem_saca(f, (int)sizeof f)) > 0) { if (ax25_to_tnc2(f, k, t, (int)sizeof t)) puts(t); tramas++; }
		}
		fclose(i);
		memset(x, 0, sizeof x);         /* callado, para las arregladas que esperan su plazo */
		for (int j = 0; j < 40; j++) { modem_audio(dec, x, 480); while ((k = modem_saca(f, (int)sizeof f)) > 0) { if (ax25_to_tnc2(f, k, t, (int)sizeof t)) puts(t); tramas++; } }
		fprintf(stderr, "%d tramas: %u limpias, %u por confianza, %u por FX.25 o IL2P\n", tramas, afsk12_cuenta.limpias, afsk12_cuenta.por_confianza, afsk12_cuenta.por_fec);
		return 0;
	}
	fprintf(stderr, "uso: fsk_bench tx 4800|9600 \"TNC2\" salida.raw [fec] | fsk_bench rx entrada.raw [4800]\n");
	return 2;
}
