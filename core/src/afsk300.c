/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Ver afsk300.h. Los correladores y el reloj de bit, de WaveX (aprs.c), por afsk.c de WAVE-X+. */
#include "afsk300.h"
#include "ax25.h"
#include "mini.h"

static const int16_t sintab[64] = { 0,1606,3196,4756,6270,7723,9102,10393,11585,12664,13622,14449,15136,15678,16068,16304,16383,16304,16068,15678,15136,14449,13622,12664,11585,10393,9102,7723,6270,4756,3196,1606,0,-1606,-3196,-4756,-6270,-7723,-9102,-10393,-11585,-12664,-13622,-14449,-15136,-15678,-16068,-16304,-16383,-16304,-16068,-15678,-15136,-14449,-13622,-12664,-11585,-10393,-9102,-7723,-6270,-4756,-3196,-1606 };
#define SIN(p) sintab[((p) >> 26) & 63]
#define COS(p) sintab[(((p) >> 26) + 16) & 63]
#define PASO_M 858993459u       /* 1600 / 8000 x 2^32 */
#define PASO_S 966367642u       /* 1800 / 8000 x 2^32 */
#define PASO_BIT 161061274u     /* 300 / 8000 x 2^32 */
#define VENTANA 27              /* un bit */
#define TIRON 16                /* de cada cambio de tono, la parte del error del reloj que se corrige */
#define FASE 0x90000000u        /* dónde ha de caer el cambio de tono en el ciclo del reloj; el bit se lee al acabar el ciclo */
#define ATAQUE 2                /* el pico y el valle suben en el acto... */
#define CAIDA 11                /* ...y bajan despacio */

static int32_t mi[VENTANA], mq[VENTANA], si[VENTANA], sq[VENTANA];
static int32_t smi, smq, ssi, ssq, lp, alto, bajo, mpk, spk;
static uint32_t pm, ps, ahora, reloj;
static int iv, ultimo;
static ax25_rx_t rx;
static afsk300_fn da;

/* ¿entra una trama? Tres banderas seguidas la abren; más banderas y los bits de la trama la mantienen hasta que se lee
 * (o hasta 3 s después de las últimas banderas, si no cuadra); se cierra 150 ms de audio después */
static uint32_t hasta, en;
static uint16_t hueco;
static uint8_t sh, seguidas, antes, leida;
int afsk300_ocupado(void) { return (int32_t)(hasta - ahora) > 0; }
static void bit_ocupado(int sym)
{
	const uint8_t b = sym == antes; antes = (uint8_t)sym;   /* NRZI: sin cambio es un 1 */
	sh = (uint8_t)(sh >> 1 | b << 7);
	if (sh == 0x7E) {
		seguidas = hueco == 7 ? (uint8_t)(seguidas < 9 ? seguidas + 1 : 9) : 0; hueco = 0;
		if (seguidas >= 2) { en = ahora; hasta = ahora + 1200; leida = 0; }
	} else if (hueco < 999) hueco++;
	if (!leida && afsk300_ocupado() && rx.h.synced && rx.h.nbits && ahora - en < 24000) hasta = ahora + 1200;
}
static void trama(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{
	(void)kind; (void)ctx;
	if (!leida) { leida = 1; hasta = ahora + 1200; }
	if (da) da(f, len, fixed);
}

void afsk300_inicio(afsk300_fn cb)
{
	da = cb;
	memset(mi, 0, sizeof mi); memset(mq, 0, sizeof mq); memset(si, 0, sizeof si); memset(sq, 0, sizeof sq);
	smi = smq = ssi = ssq = lp = alto = bajo = mpk = spk = 0; pm = ps = 0; iv = 0; reloj = 0; ultimo = 0;
	hasta = en = ahora; hueco = 999; sh = seguidas = antes = 0; leida = 1;
	ax25_rx_init(&rx, 0, trama, 0);
}

void afsk300_muestras(const int16_t *x, int n)
{
	for (int k = 0; k < n; k++, ahora++) {
		const int32_t v = x[k] >> 4;
		smi -= mi[iv]; smq -= mq[iv]; ssi -= si[iv]; ssq -= sq[iv];
		mi[iv] = v * SIN(pm) >> 14; mq[iv] = v * COS(pm) >> 14;
		si[iv] = v * SIN(ps) >> 14; sq[iv] = v * COS(ps) >> 14;
		smi += mi[iv]; smq += mq[iv]; ssi += si[iv]; ssq += sq[iv];
		iv = (iv + 1) % VENTANA;
		pm += PASO_M; ps += PASO_S;
		const int32_t am = smi < 0 ? -smi : smi, bm = smq < 0 ? -smq : smq;
		const int32_t as = ssi < 0 ? -ssi : ssi, bs = ssq < 0 ? -ssq : ssq;
		const int32_t m = am > bm ? am + bm / 2 : bm + am / 2;
		const int32_t s = as > bs ? as + bs / 2 : bs + as / 2;
		if (m > mpk) mpk += (m - mpk) >> 3; else mpk -= mpk >> 10;       /* cada tono contra su propio nivel */
		if (s > spk) spk += (s - spk) >> 3; else spk -= spk >> 10;
		const int32_t mn = mpk > 32 ? (m << 12) / mpk : 0, sn = spk > 32 ? (s << 12) / spk : 0;
		lp += (mn - sn - lp) >> 2;
		/* el corte, a media altura entre el pico y el valle: no depende de cuánto tiempo suena cada tono (en las banderas, uno
		 * de cada ocho bits), ni de que la emisora esté algo fuera de frecuencia. Con la media de cada lado, como venía, el
		 * corte se iba hacia el tono que más suena y en las banderas se colaba un bit de más */
		if (lp > alto) alto += (lp - alto) >> ATAQUE; else alto -= (alto - bajo) >> CAIDA;
		if (lp < bajo) bajo += (lp - bajo) >> ATAQUE; else bajo += (alto - bajo) >> CAIDA;
		const int32_t medio = (alto + bajo) / 2;
		const int sym = lp > medio;
		const uint32_t eran = reloj;
		reloj += PASO_BIT;
		/* Un cambio de tono ha de caer algo después de la mitad del ciclo del reloj; cada uno corrige la dieciseisava parte
		 * del error. Con la cuarta parte, como venía, un poco de ruido bastaba para que el reloj se saltara un bit */
		if (sym != ultimo) { const int32_t e = (int32_t)(reloj - FASE); reloj -= (uint32_t)(e / TIRON); ultimo = sym; }
		if (reloj < eran) {
			/* lo lejos que cae del corte, contra media distancia entre el pico y el valle: el arreglo de ax25.c solo prueba los dudosos */
			const int32_t d = lp > medio ? lp - medio : medio - lp, sal = alto - bajo;
			const int32_t q = sal > 1 ? d * 510 / sal : 0;
			ax25_rx_bitq(&rx, sym, q > 255 ? 255 : (int)q);
			bit_ocupado(sym);
		}
	}
}
