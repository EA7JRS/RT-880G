// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Recepción APRS con el código de la radio: audio s16le mono 48 kHz -> demodulador -> AX.25 -> aprs_oida (estaciones y
// mensajes), como en la emisora.
//   mcu     a 8 kHz por el nivelador (nivel.c) y afsk.c (el demodulador de WAVE-X+, tres decisores): el camino si el audio
//           llega al micro
//   mcu0    lo mismo sin el nivelador
//   modem   un solo decisor, un bit por símbolo, como entrega el CMX868
// pre: preénfasis (0,95 compensa un audio con deénfasis) · ruido: blanco, añadido antes de todo · nivel: el audio por ese número
// Con «lista», cada trama en una línea: segundo del audio, TNC2, tipo, latitud, longitud, rumbo, velocidad, altitud, cifras
// de la posición dejadas en blanco.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "afsk.h"
#include "aprs.h"
#include "nivel.h"
#define FS 48000
#define SPB 40
#define NT 121
#define ND 97
static aprs_t radio;
static long tramas, corregidas, aprs_ok, por_tipo[AP_OTHER + 1], con_pos, avisos[4], echadas;
static int lista;
static char vistas[4000][10]; static int n_vistas;
static uint32_t ahora_s;
static void trama(const uint8_t *f, int len, int kind, int fixed)
{
	(void)kind;
	static aprs_pkt_t p;
	char s[1024];
	tramas++; if (fixed) corregidas++;
	const int n = radio.est.n, es = aprs_parse(f, len, &p);
	if (es) { aprs_ok++; por_tipo[p.type <= AP_OTHER ? p.type : AP_OTHER]++; if (p.lat != APRS_NOPOS && p.lon != APRS_NOPOS) con_pos++; }
	const char *quien = es ? p.type == AP_OBJECT || p.type == AP_ITEM ? p.name : p.src : "";
	int k = 0; while (k < n_vistas && strcmp(vistas[k], quien)) k++;
	if (*quien && k == n_vistas && n_vistas < 4000) strcpy(vistas[n_vistas++], quien);
	const int llena = n == N_EST, estaba = *quien && est_busca(&radio.est, quien) >= 0;
	avisos[aprs_oida(&radio, f, len)]++;
	if (llena && !estaba && *quien && est_busca(&radio.est, quien) >= 0) echadas++;	/* entró echando a otra (los objetos no se cuentan) */
	if (!lista || ax25_to_tnc2(f, len, s, sizeof s) <= 0) return;
	size_t k2 = strlen(s);
	while (k2 && (s[k2 - 1] == '\r' || s[k2 - 1] == '\n')) s[--k2] = 0;		/* el fin de línea con que acaban muchas */
	for (char *c = s; *c; c++) if (*c == '\n' || *c == '\t') *c = ' ';	/* una trama, una línea */
	printf("%u\t%s\t%d\t", (unsigned)ahora_s, s, es ? p.type : -1);
	if (es && p.lat != APRS_NOPOS && p.lon != APRS_NOPOS) printf("%.5f\t%.5f", p.lat / 1e5, p.lon / 1e5); else printf("\t");
	printf("\t%d\t%d\t%ld\t%d\n", es ? p.course : -1, es ? p.speed : -1, es && p.alt != APRS_NOALT ? (long)p.alt : -99999L, es ? p.amb : 0);
}
static void trama_modem(const uint8_t *f, int len, int kind, int fixed, void *c) { (void)c; trama(f, len, kind, fixed); }
static double gauss(double rms)
{
	const double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0);
	return rms * sqrt(-2 * log(u)) * cos(2 * M_PI * v);
}
int main(int argc, char **argv)
{
	if (argc < 3) { fprintf(stderr, "uso: radio_bench audio.raw mcu|mcu0|modem [pre=0..1] [ruido=rms] [nivel=veces] [lista]\n"); return 2; }
	const int mcu = !strcmp(argv[2], "mcu") ? 1 : !strcmp(argv[2], "mcu0") ? 2 : 0;
	double pre = 0, ruido = 0, gana = 1;
	for (int i = 3; i < argc; i++) {
		if (!strncmp(argv[i], "pre=", 4)) pre = atof(argv[i] + 4);
		else if (!strncmp(argv[i], "ruido=", 6)) ruido = atof(argv[i] + 6);
		else if (!strncmp(argv[i], "nivel=", 6)) gana = atof(argv[i] + 6);
		else if (!strcmp(argv[i], "lista")) lista = 1;
		else { fprintf(stderr, "no entiendo %s\n", argv[i]); return 2; }
	}
	FILE *fp = fopen(argv[1], "rb"); if (!fp) { perror(argv[1]); return 1; }
	bcn_cfg_t c; memset(&c, 0, sizeof c); strcpy(c.indicativo, "EA7JRS"); c.ssid = 7;
	aprs_inicio(&radio, &c, 1);
	static ax25_rx_t r; static ax25_fec_t fec; nivel_t niv; nivel_inicio(&niv);
	if (mcu) afsk_init(trama); else ax25_rx_init(&r, &fec, trama_modem, 0);
	double hd[ND], d[ND] = {0}; int dp = 0, fase = 0;		// paso-bajo de 3,4 kHz antes de quedarse con una de cada seis
	for (int i = 0; i < ND; i++) { const int k = i - ND / 2; hd[i] = (k ? sin(2 * M_PI * 3400 * k / FS) / (M_PI * k) : 2.0 * 3400 / FS) * (0.54 - 0.46 * cos(2 * M_PI * i / (ND - 1))); }
	double h[NT], bp[NT] = {0}; int p = 0;				// paso-banda 900-2500 Hz
	for (int i = 0; i < NT; i++) { const int k = i - NT / 2; h[i] = (k ? (sin(2 * M_PI * 2500 * k / FS) - sin(2 * M_PI * 900 * k / FS)) / (M_PI * k) : 2.0 * (2500 - 900) / FS) * (0.54 - 0.46 * cos(2 * M_PI * i / (NT - 1))); }
	double mi[SPB] = {0}, mq[SPB] = {0}, si[SPB] = {0}, sq[SPB] = {0}, MI = 0, MQ = 0, SI = 0, SQ = 0, last = 0, pll = 0;
	int q = 0, prev = 0; long n = 0; short buf[4096]; size_t m; uint32_t seg = 0;
	srand(1);
	while ((m = fread(buf, 2, 4096, fp)) > 0) for (size_t i = 0; i < m; i++, n++) {
		double x = buf[i];
		if (ruido > 0) x += gauss(ruido);
		x *= gana; if (x > 32767) x = 32767; else if (x < -32768) x = -32768;	// lo que no cabe en 16 bits se recorta, como en un conversor
		const double e = x - pre * last; last = x;
		if (n / FS != seg) { seg = (uint32_t)(n / FS); radio.s = ahora_s = seg; }	// el reloj de la radio, al paso del audio
		if (mcu) {
			d[dp] = e; if (++dp == ND) dp = 0;
			if (++fase < 6) continue;
			fase = 0;
			double y = 0; for (int k = 0, j = dp; k < ND; k++) { if (--j < 0) j = ND - 1; y += hd[k] * d[j]; }
			int16_t v = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : lrint(y));
			if (mcu == 1) nivel(&niv, &v, 1);
			afsk_samples(&v, 1);
			continue;
		}
		bp[p] = e; double y = 0; for (int k = 0, j = p; k < NT; k++) { y += h[k] * bp[j]; if (--j < 0) j = NT - 1; }
		if (++p == NT) p = 0;
		const double a = 2 * M_PI * 1200 * (n % FS) / FS, b = 2 * M_PI * 2200 * (n % FS) / FS;
		MI -= mi[q]; MQ -= mq[q]; SI -= si[q]; SQ -= sq[q];
		mi[q] = y * cos(a); mq[q] = y * sin(a); si[q] = y * cos(b); sq[q] = y * sin(b);
		MI += mi[q]; MQ += mq[q]; SI += si[q]; SQ += sq[q]; if (++q == SPB) q = 0;
		const int tone = MI * MI + MQ * MQ > SI * SI + SQ * SQ;
		pll += 1.0 / SPB;
		if (tone != prev) { pll -= (pll - 0.5) * 0.25; prev = tone; }
		if (pll >= 1) { pll -= 1; ax25_rx_bit(&r, tone); }
	}
	static const char *const tipo[] = { "nada", "posicion", "mic-e", "objeto", "item", "estado", "mensaje", "acuse", "rechazo", "boletin", "tiempo", "telemetria", "consulta", "otro" };
	fprintf(stderr, "%s %s pre=%g ruido=%g nivel=%g: %ld tramas (%ld corregidas), %ld APRS, %ld con posicion\n", argv[1], argv[2], pre, ruido, gana, tramas, corregidas, aprs_ok, con_pos);
	fprintf(stderr, "  tipos:"); for (int i = 0; i <= AP_OTHER; i++) if (por_tipo[i]) fprintf(stderr, " %s %ld", tipo[i], por_tipo[i]); fprintf(stderr, "\n");
	fprintf(stderr, "  radio: %d estaciones y objetos distintos en %u min; en la lista caben %d y %ld veces entro una echando a otra; %ld avisos de emergencia\n", n_vistas, (unsigned)(ahora_s / 60), N_EST, echadas, avisos[APRS_EMERGENCIA]);
	return 0;
}
