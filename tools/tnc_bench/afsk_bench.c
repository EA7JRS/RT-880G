/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El APRS de 1200 con señal débil: el demodulador de la radio (core/src/afsk12.c, por modem_audio() como en la radio)
 * contra otros programas, con archivos de audio de 48 000 muestras por segundo, mono, de 16 bits (en crudo o .wav):
 *   afsk_bench rx audio [lista]             lo que la radio lee. Con «lista», cada trama en una línea: segundo, TNC2 y
 *                                           cómo salió (limpia o corregida)
 *   afsk_bench ruido audio salida.wav rms semilla     el mismo audio con ruido blanco gaussiano de ese valor eficaz
 *   afsk_bench tx tramas.txt fec salida.wav [desenfasis]   las tramas (TNC2, una por línea) en AFSK 1200, una tras otra,
 *                                           con la corrección de errores que se diga (0 AX.25, 1 a 3 FX.25 16 / 32 / 64,
 *                                           4 IL2P+CRC): lo que la radio pone en el aire, visto desde el discriminador
 *                                           de quien la oye. Con «desenfasis», el tono de 2200 Hz a la mitad
 * Guion de la comparación con Dire Wolf: debil.sh. Resultados: docs/pruebas/APRS-SENAL-DEBIL.md */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "afsk12.h"
#include "ax25.h"
#include "modem.h"

static void cabecera(FILE *o, uint32_t bytes)
{
	const uint32_t h[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, 48000, 96000, 0x00100002, 0x61746164, bytes };
	fwrite(h, 4, 11, o);
}
static FILE *abre(const char *nombre)
{
	FILE *f = fopen(nombre, "rb");
	const size_t l = strlen(nombre);
	if (f && l > 4 && !strcmp(nombre + l - 4, ".wav")) fseek(f, 44, SEEK_SET);
	return f;
}
static int16_t corta(double v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : lrint(v)); }

static void bloque(const int16_t *b, int nb, long n, int lista)
{
	static uint32_t antes;
	uint8_t f[AX25_MAX];
	char s[1024];
	modem_audio(DEC_APRS12, b, nb);
	for (int len; (len = modem_saca(f, sizeof f)) > 0; antes = modem_cuenta.corregidas) {
		if (!lista || ax25_to_tnc2(f, len, s, sizeof s) <= 0) continue;
		for (char *q = s; *q; q++) if (*q == '\n' || *q == '\t' || *q == '\r') *q = ' ';
		printf("%ld\t%s\t%s\n", n / 12000, s, modem_cuenta.corregidas != antes ? "corregida" : "limpia");
	}
}
static int rx(const char *nombre, int lista)
{
	enum { ND = 63 };       /* de 48 000 a 12 000: paso-bajo de 4 kHz y una de cada cuatro */
	double hd[ND], d[ND] = { 0 };
	int dp = 0, par = 0, nb = 0;
	long n = 0;
	static int16_t in[4096], b[120];
	size_t m;
	FILE *fp = abre(nombre);
	if (!fp) { fprintf(stderr, "no se abre %s\n", nombre); return 1; }
	for (int i = 0; i < ND; i++) { const int k = i - ND / 2; hd[i] = (k ? sin(2 * M_PI * 4000 * k / 48000.) / (M_PI * k) : 2. * 4000 / 48000) * (.54 - .46 * cos(2 * M_PI * i / (ND - 1))); }
	modem_reinicia();
	while ((m = fread(in, 2, 4096, fp)) > 0) for (size_t i = 0; i < m; i++) {
		d[dp] = in[i]; if (++dp == ND) dp = 0;
		if (++par < 4) continue;
		par = 0;
		double x = 0;
		for (int k = 0, j = dp; k < ND; k++) { if (--j < 0) j = ND - 1; x += hd[k] * d[j]; }
		b[nb++] = corta(x); n++;
		if (nb < 120) continue;
		bloque(b, nb, n, lista); nb = 0;
	}
	fclose(fp);
	memset(b, 0, sizeof b);         /* y dos segundos callado, para las arregladas que esperan su plazo */
	for (int i = 0; i < 200; i++) bloque(b, 120, n += 120, lista);
	fprintf(stderr, "%u tramas: %u limpias, %u arregladas por confianza (con 1, 2 y 3 bits: %u, %u y %u), %u por FX.25 o IL2P; %u pruebas de bits; %u perdidas por cola llena\n",
		afsk12_cuenta.tramas, afsk12_cuenta.limpias, afsk12_cuenta.por_confianza, afsk12_cuenta.de[0], afsk12_cuenta.de[1], afsk12_cuenta.de[2], afsk12_cuenta.por_fec, afsk12_cuenta.intentos, modem_cuenta.perdidas);
	return 0;
}
static uint64_t sem;
static double uni(void) { sem ^= sem << 13; sem ^= sem >> 7; sem ^= sem << 17; return (double)(sem >> 11) / 9007199254740992.; }
static int ruido(const char *entra, const char *sale, double rms, int semilla)
{
	static int16_t b[65536];
	size_t k;
	FILE *i = abre(entra), *o = fopen(sale, "wb");
	if (!i || !o) { fprintf(stderr, "no se abre\n"); return 1; }
	const long de = ftell(i);
	fseek(i, 0, SEEK_END); const uint32_t n = (uint32_t)(ftell(i) - de); fseek(i, de, SEEK_SET);
	sem = 88172645463325252ull ^ (uint64_t)semilla * 2654435761u;
	cabecera(o, n);
	while ((k = fread(b, 2, 65536, i)) > 0) {
		if (rms > 0) for (size_t j = 0; j < k; j += 2) {
			const double a = sqrt(-2 * log(uni() + 1e-300)) * rms, t = 2 * M_PI * uni();
			b[j] = corta(b[j] + a * cos(t));
			if (j + 1 < k) b[j + 1] = corta(b[j + 1] + a * sin(t));
		}
		fwrite(b, 2, k, o);
	}
	fclose(o); fclose(i);
	return 0;
}
#define PICO 11600.     /* como el de la pista 1 del TNC Test CD (8220 de valor eficaz) */
static int tx(const char *tramas, int fec, const char *sale, int desenfasis)
{
	static uint8_t bits[900];
	static int16_t x[40];
	uint8_t f[AX25_MAX];
	char l[700];
	double fase = 0;
	uint32_t muestras = 0;
	int van = 0, otro = 0;
	FILE *i = fopen(tramas, "r"), *o = fopen(sale, "wb");
	if (!i || !o) { fprintf(stderr, "no se abre\n"); return 1; }
	cabecera(o, 0);
	memset(x, 0, sizeof x);
	while (fgets(l, sizeof l, i)) {
		l[strcspn(l, "\r\n")] = 0;
		const int len = ax25_from_tnc2(l, f, (int)sizeof f);
		if (!len) continue;
		if (ax25_tx_kind(f, len, fec) != fec) otro++;
		const int nb = ax25_tx_bits(f, len, fec, 30, bits, (int)sizeof bits);  /* 30 banderas: un cuarto de segundo de TXDELAY */
		if (!nb) continue;
		for (int k = 0; k < nb; k++) {
			const int tono = bits[k >> 3] >> (7 - (k & 7)) & 1;
			for (int j = 0; j < 40; j++) { fase += 2 * M_PI * (tono ? 1200 : 2200) / 48000; x[j] = corta(PICO * (!tono && desenfasis ? .5 : 1) * sin(fase)); }
			fwrite(x, 2, 40, o); muestras += 40;
		}
		memset(x, 0, sizeof x);
		for (int k = 0; k < 360; k++) { fwrite(x, 2, 40, o); muestras += 40; }  /* 0,3 s callado */
		van++;
	}
	fseek(o, 0, SEEK_SET); cabecera(o, muestras * 2);
	fclose(o); fclose(i);
	fprintf(stderr, "%d tramas, %.0f s; %d no caben así y van en AX.25\n", van, muestras / 48000., otro);
	return 0;
}
int main(int argc, char **argv)
{
	if (argc >= 3 && !strcmp(argv[1], "rx")) return rx(argv[2], argc > 3 && !strcmp(argv[3], "lista"));
	if (argc == 6 && !strcmp(argv[1], "ruido")) return ruido(argv[2], argv[3], atof(argv[4]), atoi(argv[5]));
	if (argc >= 5 && !strcmp(argv[1], "tx")) return tx(argv[2], atoi(argv[3]), argv[4], argc > 5);
	fprintf(stderr, "uso: afsk_bench rx audio [lista] | ruido audio salida.wav rms semilla | tx tramas.txt fec salida.wav [desenfasis]\n");
	return 2;
}
