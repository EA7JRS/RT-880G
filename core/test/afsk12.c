/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El demodulador AFSK 1200 de señal débil (afsk12.c), con audio hecho aquí: limpio, con ruido, con y sin desénfasis,
 * flojo, con el reloj desviado, con FX.25 e IL2P, con bits rotos, y lo que no debe inventarse. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "afsk12.h"
#include "ax25.h"
extern int ax25_fix_bits;
static int n, mal;
#define V(c, ...) do { n++; if (!(c)) { mal++; printf("FALLO %d %s: ", __LINE__, #c); printf(__VA_ARGS__); puts(""); } } while (0)
static uint32_t az = 1;
static double azar(void) { double s = 0; for (int i = 0; i < 12; i++) { az = az * 1664525u + 1013904223u; s += az / 4294967296.; } return s - 6; }

static char oida[16][400];
static int n_oidas, n_corregidas;
static void trama(const uint8_t *f, int len, int corregida)
{
	if (n_oidas < 16 && ax25_to_tnc2(f, len, oida[n_oidas], sizeof oida[0]) > 0) n_oidas++;
	n_corregidas += corregida;
}
typedef struct {
	double nivel, ruido;    /* amplitud del tono de 1200 Hz y desviación del ruido, en cuentas */
	double espacio;         /* el de 2200 Hz frente al de 1200: 1 plano, 0,5 con desénfasis, 2 con preénfasis sin compensar */
	double reloj;           /* 1.01: el emisor va un 1 % deprisa */
	int fec, rompe, rompe2, rompe3; /* bits del aire que llegan mal (0: ninguno), contados desde el principio de la trama */
	int duro;               /* 1: el tono cambiado, entero; 0: los dos tonos a la vez y algo más del que no es, como con una interferencia */
	int banderas, pegadas;  /* banderas de entrada; pegadas: la segunda trama, tras una sola bandera */
	int reves;              /* los dos tonos cambiados (un receptor que da el audio invertido): a AX.25 le da igual; a IL2P, no */
	int muchos, paso;       /* o muchos bits mal: desde rompe, uno cada paso */
} caso_t;
static const caso_t NORMAL = { 6000, 0, 1, 1, FEC_AX25, 0, 0, 0, 0, 40, 0, 0, 0, 0 };
static uint8_t aire[6000];
static double fase, otra_fase;
static int16_t blq[120]; static int nb;
static void saca(double v) { blq[nb++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); if (nb == 120) { afsk12_muestras(blq, nb); afsk12_trabaja(4000); nb = 0; } }
static void silencio(double seg, double ruido) { for (int i = 0; i < seg * AFSK12_FS; i++) saca(ruido * azar()); }
/* una trama, o dos pegadas: el audio, a 12 000 muestras por segundo */
static void emite(const char *tnc2, const char *otra, caso_t c)
{
	uint8_t f[340];
	const char *t[2] = { tnc2, otra };
	double pos = 0;         /* por dónde va el bit, en muestras */
	for (int k = 0; k < 2 && t[k]; k++) {
		const int len = ax25_from_tnc2(t[k], f, sizeof f);
		const int bits = ax25_tx_bits(f, len, c.fec, k && c.pegadas ? 1 : c.banderas, aire, sizeof aire);
		const int base = k ? 0 : c.banderas * 8;
		for (int i = 0; i < bits; i++) {
			int tono = (aire[i >> 3] >> (7 - (i & 7)) & 1) ^ c.reves;
			const int d = i - base - c.rompe;
			const int roto = !k && ((c.rompe && i == base + c.rompe) || (c.rompe2 && i == base + c.rompe2) || (c.rompe3 && i == base + c.rompe3)
				|| (c.muchos && d >= 0 && d < c.muchos * c.paso && d % c.paso == 0));
			if (roto && c.duro) tono ^= 1;
			pos += AFSK12_FS / 1200. / c.reloj;
			for (; pos >= 1; pos -= 1) {
				fase += 2 * M_PI * (tono ? 1200 : 2200) * c.reloj / AFSK12_FS; otra_fase += 2 * M_PI * (tono ? 2200 : 1200) * c.reloj / AFSK12_FS;
				double v = c.nivel * (tono ? 1 : c.espacio) * sin(fase);
				if (roto && !c.duro) v = .2 * v + .9 * c.nivel * (tono ? c.espacio : 1) * sin(otra_fase);
				saca(v + c.ruido * azar());
			}
		}
		if (!c.pegadas) silencio(.05, c.ruido);
	}
}
static void prueba(const char *tnc2, const char *otra, caso_t c)
{
	afsk12_inicio(trama); n_oidas = n_corregidas = 0; nb = 0; fase = otra_fase = 0;
	silencio(.2, c.ruido);
	emite(tnc2, otra, c);
	silencio(.3 + AFSK12_ESPERA / (double)AFSK12_FS, c.ruido);     /* y tiempo para las que esperan */
}
/* ---- FSK de dos niveles (G3RUH), a cinco muestras por bit ---- */
typedef struct {
	double nivel, ruido, dc;        /* amplitud, desviación del ruido y continua (un receptor fuera de frecuencia), en cuentas */
	double reloj;
	int fec, rompe, reves, banderas;        /* rompe: un bit del aire cambiado entero (0: ninguno) */
} caso5_t;
static const caso5_t NORMAL5 = { 6000, 0, 0, 1, FEC_AX25, 0, 0, 20 };
static void saca5(double v) { blq[nb++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); if (nb == 120) { g3ruh_muestras(blq, nb); afsk12_trabaja(nb * 8); nb = 0; } }
static void silencio5(double bits, double ruido, double dc) { for (int i = 0; i < bits * 5; i++) saca5(dc + ruido * azar()); }
static void emite5(const char *tnc2, caso5_t c)
{
	static const double forma[5] = { 1 / 9., 2 / 9., 3 / 9., 2 / 9., 1 / 9. };      /* el filtro del emisor, más o menos */
	uint8_t f[340];
	double h[5] = { 0 }, pos = 0;
	uint32_t lfsr = 0;
	const int len = ax25_from_tnc2(tnc2, f, sizeof f), il = c.fec == FEC_IL2P && ax25_tx_kind(f, len, c.fec) == FEC_IL2P;
	const int bits = ax25_tx_bits(f, len, c.fec, c.banderas, aire, sizeof aire);
	for (int i = 0; i < bits + 40; i++) {
		const int tono = i < bits ? aire[i >> 3] >> (7 - (i & 7)) & 1 : 0;
		int b = il ? tono : !tono;                              /* como fsk48.c: NRZI al revés que en AFSK... */
		if (!il) { b = (b ^ (int)(lfsr >> 16) ^ (int)(lfsr >> 11)) & 1; lfsr = (lfsr << 1 | (uint32_t)b) & 0x1FFFF; }       /* ...y revuelto */
		if (c.rompe && i == c.banderas * 8 + c.rompe) b ^= 1;
		pos += 5 / c.reloj;
		for (; pos >= 1; pos -= 1) {
			double v = 0;
			memmove(h, h + 1, sizeof h - sizeof h[0]); h[4] = (b ^ c.reves) ? 1 : -1;
			for (int k = 0; k < 5; k++) v += forma[k] * h[k];
			saca5(c.dc + c.nivel * v + c.ruido * azar());
		}
	}
}
static void prueba5(const char *tnc2, caso5_t c)
{
	g3ruh_inicio(trama); n_oidas = n_corregidas = 0; nb = 0;
	silencio5(300, c.ruido, c.dc);
	emite5(tnc2, c);
	silencio5(2200, c.ruido, c.dc);          /* y tiempo para las que esperan */
}
#define T1 "EA7JRS-9>APLJRT,WIDE1-1,WIDE2-1:!3632.10N/00617.50W>090/036/A=000120 RT-880G"
#define T2 "EA7ABC>APRS,EA7XYZ-3*:>en pruebas"
static const char *const LARGA = "EA7JRS-7>APLJRT,EA7XYZ-3*,WIDE2-1::EA7ABC-12:0123456789 abcdefghijklmnopqrstuvwxyz ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789{42";

int main(void)
{
	caso_t c;
	/* limpia: una vez, sin corregir, con cualquier nivel y cualquier reparto entre los dos tonos */
	static const double niveles[] = { 60, 300, 3000, 12000, 30000 }, repartos[] = { .35, .5, .7, 1, 1.4, 2, 2.8 };
	for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) {
		c = NORMAL; c.nivel = niveles[i] / (repartos[j] > 1 ? repartos[j] : 1); c.espacio = repartos[j];
		prueba(T1, 0, c);
		V(n_oidas == 1 && !strcmp(oida[0], T1) && !n_corregidas, "nivel %.0f, espacio x%.2f: %d tramas, %d corregidas", niveles[i], repartos[j], n_oidas, n_corregidas);
	}
	/* el reloj (el del emisor o el nuestro, que sale de un oscilador de ±2,5 %), hasta un 2,5 % fuera, y la trama larga */
	for (double r = .975; r < 1.0251; r += .005) { c = NORMAL; c.banderas = 30; c.reloj = r; prueba(LARGA, 0, c); V(n_oidas == 1 && !strcmp(oida[0], LARGA), "reloj %.4f: %d", r, n_oidas); }
	/* pocas banderas de entrada: con dos basta */
	for (int b = 2; b <= 6; b++) { c = NORMAL; c.banderas = b; prueba(T1, 0, c); V(n_oidas == 1, "%d banderas: %d", b, n_oidas); }
	/* dos tramas seguidas, con una sola bandera entre las dos; y la misma dos veces, que son dos */
	c = NORMAL; c.pegadas = 1; prueba(T1, T2, c); V(n_oidas == 2 && !strcmp(oida[0], T1) && !strcmp(oida[1], T2), "pegadas: %d", n_oidas);
	c = NORMAL; prueba(T1, T1, c); V(n_oidas == 2 && afsk12_cuenta.repetidas >= 6, "la misma dos veces: %d, %u repetidas", n_oidas, afsk12_cuenta.repetidas);
	/* FX.25 e IL2P: limpias, y con un bit cambiado en mitad, que es lo que arreglan. Una vez cada una */
	for (int fec = FEC_FX25_16; fec <= FEC_IL2P; fec++) for (int r = 0; r <= 1; r++) {
		c = NORMAL; c.fec = fec; c.duro = 1; c.rompe = r ? 400 : 0; prueba(T1, 0, c);
		V(n_oidas == 1 && !strcmp(oida[0], T1), "FEC %d, roto %d: %d", fec, r, n_oidas);
	}
	/* IL2P+CRC: del derecho y del revés; con ruido, por confianza y con su CRC; con tres tonos cambiados enteros (más de
	 * lo que arregla su Reed-Solomon), nada; y detrás de ella, una de AX.25, que entra igual */
	c = NORMAL; c.fec = FEC_IL2P; c.reves = 1; prueba(T1, 0, c); V(n_oidas == 1 && !strcmp(oida[0], T1), "IL2P del revés: %d", n_oidas);
	c = NORMAL; c.reves = 1; prueba(T1, 0, c); V(n_oidas == 1 && !strcmp(oida[0], T1), "AX.25 del revés: %d", n_oidas);
	for (int db = 2; db >= -1; db--) { int salen = 0, conf = 0, falsas = 0;      /* con ruido: a 2 dB el Reed-Solomon (16 bytes de control por bloque) llega solo; más abajo, lo que falta lo ponen los bits dudosos */
	  for (int k = 0; k < 40; k++) {
		c = NORMAL; c.fec = FEC_IL2P; c.reloj = 1 + (k % 5 - 2) * .002; c.ruido = c.nivel * sqrt(.5) / pow(10, db / 20.);
		prueba(k & 1 ? T1 : LARGA, 0, c);
		const int ok = n_oidas >= 1 && !strcmp(oida[0], k & 1 ? T1 : LARGA);
		salen += ok; conf += (int)afsk12_cuenta.por_confianza; falsas += n_oidas - ok;
	  }
	  printf("IL2P con ruido (%d dB): salen %d de 40, %d de ellas por confianza\n", db, salen, conf);
	  V(!falsas, "IL2P con ruido %d dB: %d falsas", db, falsas);
	  if (db == 2) V(salen >= 39, "IL2P con ruido 2 dB: %d de 40", salen);
	  if (db == 1) V(salen >= 24 && conf >= 3, "IL2P con ruido %d dB: %d de 40, %d por confianza", db, salen, conf); }
	/* ocho tonos cambiados enteros, en ocho bytes del cuerpo: los arregla el Reed-Solomon; nueve, no, y no sale nada */
	c = NORMAL; c.fec = FEC_IL2P; c.duro = 1; c.rompe = 200; c.muchos = 8; c.paso = 11; prueba(T1, 0, c);
	V(n_oidas == 1 && !strcmp(oida[0], T1) && n_corregidas == 1, "IL2P con ocho tonos cambiados enteros: %d", n_oidas);
	c = NORMAL; c.fec = FEC_IL2P; c.duro = 1; c.rompe = 200; c.muchos = 9; c.paso = 11; prueba(T1, 0, c);
	V(n_oidas == 0, "IL2P con nueve tonos cambiados enteros: %d", n_oidas);
	afsk12_inicio(trama); n_oidas = n_corregidas = 0; nb = 0; silencio(.2, 0);
	c = NORMAL; c.fec = FEC_IL2P; emite(T1, 0, c); c = NORMAL; c.banderas = 3; emite(T2, 0, c); silencio(.3, 0);
	V(n_oidas == 2 && !strcmp(oida[0], T1) && !strcmp(oida[1], T2), "AX.25 detrás de IL2P: %d", n_oidas);
	/* AX.25 con un tono cambiado entero, que el demodulador lee con toda confianza: no se arregla (ni se inventa nada) */
	c = NORMAL; c.duro = 1; c.rompe = 137; prueba(T1, 0, c);
	V(n_oidas == 0 && !afsk12_cuenta.tramas, "un tono cambiado: %d tramas, %d corregidas", n_oidas, n_corregidas);
	/* Con uno, dos y tres bits dudosos, que el demodulador lee mal pero sabe que son dudosos: salen por confianza, y se
	 * dice que van corregidas. (Algún decisor puede leerla bien, y entonces sale limpia; y un error que hace una
	 * bandera en mitad de la trama no tiene arreglo) */
	int sale[3] = { 0, 0, 0 }, cf[3] = { 0, 0, 0 };
	for (int r = 100; r < 500; r += 41) for (int k = 0; k < 3; k++) {
		c = NORMAL; c.rompe = r; c.rompe2 = k >= 1 ? r + 90 : 0; c.rompe3 = k >= 2 ? r + 200 : 0; prueba(T1, 0, c);
		sale[k] += n_oidas == 1 && !strcmp(oida[0], T1); cf[k] += afsk12_cuenta.por_confianza;
		V(n_oidas == 0 || (n_oidas == 1 && !strcmp(oida[0], T1)), "%d bits dudosos desde el %d: %d tramas, %s", k + 1, r, n_oidas, oida[0]);
		V(n_corregidas == (int)afsk12_cuenta.por_confianza && afsk12_cuenta.por_fec == 0, "%d bits dudosos desde el %d: %d corregidas", k + 1, r, n_corregidas);
	}
	printf("de 10 tramas: con un bit dudoso salen %d (%d por confianza); con dos, %d (%d); con tres, %d (%d)\n", sale[0], cf[0], sale[1], cf[1], sale[2], cf[2]);
	V(sale[0] >= 9 && sale[1] >= 9 && sale[2] >= 8 && cf[0] + cf[1] + cf[2] >= 10, "bits dudosos: %d, %d y %d de 10", sale[0], sale[1], sale[2]);
	/* una arreglada espera su plazo: no sale antes, y sale después */
	c = NORMAL; c.rompe = 141; c.rompe2 = 231;
	afsk12_inicio(trama); n_oidas = n_corregidas = 0; nb = 0; silencio(.2, 0); emite(T1, 0, c); silencio(.8, 0);
	V(n_oidas == 0 && !afsk12_trabaja(100000), "antes del plazo: %d", n_oidas);
	silencio(.6, 0); V(n_oidas == 1 && n_corregidas == 1 && !strcmp(oida[0], T1), "después del plazo: %d", n_oidas);
	/* una trama rota que al arreglarla no tiene pinta de APRS (aquí, con un control dentro) no se da por buena; limpia, sí */
	c = NORMAL; c.rompe = 60; c.rompe2 = 150; prueba("EA7JRS-9>APLJRT:>\x01\x02 binario", 0, c); V(n_oidas == 0, "binaria corregida: %d", n_oidas);
	c = NORMAL; prueba("EA7JRS-9>APLJRT:>\x01\x02 binario", 0, c); V(n_oidas == 1, "binaria limpia: %d", n_oidas);
	c = NORMAL; c.rompe = 60; c.rompe2 = 150; prueba(T2, 0, c); V(n_oidas == 1 && !strcmp(oida[0], T2), "la de texto, con los mismos dos bits: %d", n_oidas);
	/* con ruido: plano y con desénfasis. SNR: la potencia de los tonos frente a la del ruido en los 6 kHz del audio */
	puts("de 40 tramas, con ruido blanco (dB en 6 kHz):   plano   desénfasis   de ellas, corregidas");
	for (int snr = 12; snr >= -3; snr -= 3) {
		int bien[2] = { 0, 0 }, corr = 0, falsas = 0;
		for (int e = 0; e < 2; e++) for (int k = 0; k < 40; k++) {
			c = NORMAL; c.espacio = e ? .5 : 1; c.reloj = 1 + (k % 5 - 2) * .002;
			c.ruido = c.nivel * sqrt((1 + c.espacio * c.espacio) / 4) / pow(10, snr / 20.);
			prueba(k & 1 ? T1 : LARGA, 0, c);
			const int ok = n_oidas >= 1 && !strcmp(oida[0], k & 1 ? T1 : LARGA);
			bien[e] += ok; corr += ok && n_corregidas; falsas += n_oidas - ok;
		}
		printf("  %3d dB %38d %10d %12d\n", snr, bien[0], bien[1], corr);
		V(!falsas, "%d dB: %d falsas", snr, falsas);
		if (snr >= 9) V(bien[0] == 40 && bien[1] == 40, "%d dB: %d y %d de 40", snr, bien[0], bien[1]);
		if (snr == 6) V(bien[0] >= 38 && bien[1] >= 34, "%d dB: %d y %d de 40", snr, bien[0], bien[1]);
		if (snr == 3) V(bien[0] >= 30, "%d dB: %d de 40", snr, bien[0]);
	}
	/* solo ruido, un minuto, fuerte y flojo: nada */
	for (int k = 0; k < 2; k++) {
		afsk12_inicio(trama); n_oidas = 0; nb = 0;
		silencio(60, k ? 8000 : 200); while (afsk12_trabaja(100000)) { }
		V(n_oidas == 0 && afsk12_cuenta.tramas == 0, "solo ruido: %d tramas", n_oidas);
		V(afsk12_cuenta.intentos > 100, "solo ruido: %u intentos", afsk12_cuenta.intentos);
	}
	/* un tono fijo, silencio, y saturado: ni tramas ni cuelgues */
	afsk12_inicio(trama); n_oidas = 0; nb = 0;
	for (int i = 0; i < 3 * AFSK12_FS; i++) saca(20000 * sin(2 * M_PI * 1200 * i / AFSK12_FS));
	for (int i = 0; i < AFSK12_FS; i++) saca(0);
	for (int i = 0; i < AFSK12_FS; i++) saca(i & 1 ? 32767 : -32768);
	c = NORMAL; emite(T1, 0, c); silencio(.3, 0);
	V(n_oidas == 1 && !strcmp(oida[0], T1), "tras tono, silencio y saturado: %d", n_oidas);
	V(ax25_fix_bits == 1, "el arreglo de ax25.c, que es de los demás, se queda como estaba");
	/* ocupado: mientras llega y un poco después */
	afsk12_inicio(trama); nb = 0;
	int falso = 0;
	for (int i = 0; i < 600; i++) { silencio(.1, 3000); falso += afsk12_ocupado(); }
	printf("con solo ruido, un minuto: ocupado el %.1f %% del tiempo\n", falso / 6.);
	V(falso < 30, "ocupado con solo ruido: %d de 600", falso);
	c = NORMAL; emite(T1, 0, c); V(afsk12_ocupado(), "libre con una trama recién llegada");
	silencio(.5, 0); V(!afsk12_ocupado(), "ocupado medio segundo después");
	/* y a mitad de una trama larga, también */
	afsk12_inicio(trama); nb = 0; silencio(.2, 100);
	{ uint8_t f[340]; const int len = ax25_from_tnc2(LARGA, f, sizeof f), bits = ax25_tx_bits(f, len, FEC_AX25, 40, aire, sizeof aire); int oc = 0, de = 0;
	  for (int i = 0; i < bits; i++) { const int tono = aire[i >> 3] >> (7 - (i & 7)) & 1; for (int k = 0; k < 10; k++) { fase += 2 * M_PI * (tono ? 1200 : 2200) / AFSK12_FS; saca(6000 * sin(fase)); } if (i > 400 && i % 50 == 0) { de++; oc += afsk12_ocupado(); } }
	  V(oc == de, "ocupado a mitad de trama: %d de %d", oc, de); }
	/* ---- FSK (G3RUH) ---- */
	caso5_t g;
	/* limpia: con cualquier nivel, con continua a un lado y a otro, y del derecho y del revés */
	static const double niv5[] = { 150, 1500, 8000, 24000 }, dcs[] = { 0, .4, -.4, 1.5 };
	for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) for (int r = 0; r < 2; r++) {
		g = NORMAL5; g.nivel = niv5[i] / (1 + fabs(dcs[j]) * .3); g.dc = dcs[j] * g.nivel; g.reves = r;
		prueba5(r ? LARGA : T1, g);
		V(n_oidas == 1 && !strcmp(oida[0], r ? LARGA : T1) && !n_corregidas, "FSK nivel %.0f, continua %.1f, revés %d: %d tramas, %d corregidas", niv5[i], dcs[j], r, n_oidas, n_corregidas);
	}
	for (double r = .985; r < 1.0151; r += .005) { g = NORMAL5; g.banderas = 120; g.reloj = r; prueba5(LARGA, g); V(n_oidas == 1 && !strcmp(oida[0], LARGA), "FSK reloj %.4f: %d", r, n_oidas); }      /* hasta un 1,5 % */
	for (int b = 4; b <= 12; b += 2) { g = NORMAL5; g.banderas = b; prueba5(T1, g); printf("FSK con %d banderas: %d\n", b, n_oidas); if (b >= 8) V(n_oidas == 1, "FSK con %d banderas: %d", b, n_oidas); }
	/* FX.25 e IL2P (este, también del revés): limpias y con un bit cambiado. AX.25 con un bit cambiado entero, nada */
	for (int fec = FEC_FX25_16; fec <= FEC_IL2P; fec++) for (int r = 0; r <= 1; r++) {
		g = NORMAL5; g.fec = fec; g.rompe = r ? 333 : 0; g.reves = fec == FEC_IL2P && r; prueba5(T1, g);
		V(n_oidas == 1 && !strcmp(oida[0], T1), "FSK FEC %d, roto %d: %d", fec, r, n_oidas);
	}
	g = NORMAL5; g.rompe = 333; prueba5(T1, g); V(n_oidas == 0, "FSK, AX.25 con un bit cambiado: %d", n_oidas);
	/* con ruido */
	puts("FSK, de 40 tramas, con ruido blanco (dB):    AX.25   IL2P+CRC   por confianza");
	for (int snr = 15; snr >= 3; snr -= 3) {
		int bien[2] = { 0, 0 }, conf = 0, falsas = 0;
		for (int e = 0; e < 2; e++) for (int k = 0; k < 40; k++) {
			g = NORMAL5; g.fec = e ? FEC_IL2P : FEC_AX25; g.reloj = 1 + (k % 5 - 2) * .002; g.dc = (k % 3 - 1) * 1500; g.ruido = g.nivel * .75 / pow(10, snr / 20.);
			prueba5(k & 1 ? T1 : LARGA, g);
			const int ok = n_oidas >= 1 && !strcmp(oida[0], k & 1 ? T1 : LARGA);
			bien[e] += ok; conf += (int)afsk12_cuenta.por_confianza; falsas += n_oidas - ok;
		}
		printf("  %3d dB %38d %10d %12d\n", snr, bien[0], bien[1], conf);
		V(!falsas, "FSK %d dB: %d falsas", snr, falsas);
		if (snr >= 12) V(bien[0] == 40 && bien[1] == 40, "FSK %d dB: %d y %d de 40", snr, bien[0], bien[1]);
		if (snr == 9) V(bien[0] >= 34 && bien[1] >= 34, "FSK %d dB: %d y %d de 40", snr, bien[0], bien[1]);
		if (snr == 3) V(bien[0] >= 25 && bien[1] >= 30 && conf >= 3, "FSK %d dB: %d y %d de 40, %d por confianza", snr, bien[0], bien[1], conf);
	}
	/* solo ruido, medio minuto de 9600: nada. Y ocupado, casi nunca; con una trama, sí */
	{ int oc = 0;
	  g3ruh_inicio(trama); n_oidas = 0; nb = 0;
	  for (int i = 0; i < 300; i++) { silencio5(960, 3000, 0); oc += afsk12_ocupado(); }
	  V(n_oidas == 0 && afsk12_cuenta.tramas == 0 && afsk12_cuenta.intentos > 100, "FSK, solo ruido: %d tramas, %u intentos", n_oidas, afsk12_cuenta.intentos);
	  V(oc < 15, "FSK ocupado con solo ruido: %d de 300", oc);
	  g = NORMAL5; emite5(LARGA, g); V(afsk12_ocupado(), "FSK libre con una trama recién llegada");
	  silencio5(2000, 0, 0); V(!afsk12_ocupado() && n_oidas == 1, "FSK ocupado después: %d", n_oidas); }
	/* y de vuelta al AFSK, que comparte la memoria */
	c = NORMAL; prueba(T1, 0, c); V(n_oidas == 1 && !strcmp(oida[0], T1), "AFSK tras el FSK: %d", n_oidas);
	printf("afsk12: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
