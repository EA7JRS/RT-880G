/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "vorid.h"

/* 8000/s -> a cero desde 1020 Hz -> bloques de 5 ms -> 40 ms coherentes en 7 tonos (±60 Hz), cada 20 ms -> el logaritmo de
 * la amplitud, en un anillo de 30 s. De ahí, dos caminos: la pasada suelta, y las repeticiones superpuestas con el
 * periodo que da la autocorrelación. */
#define N_TONOS 7
#define N_ANILLO 1500           /* 30 s */
#define N_CORR 900              /* 18 s */
#define DE_LAG 200              /* 4 s */
#define A_LAG 600               /* 12 s */
#define N_VOTOS 4

vorid_t vorid;
static struct {
	uint32_t fase;
	int32_t i, q; int k;
	int32_t bi[8], bq[8]; uint32_t nb;      /* los ocho últimos bloques */
	uint32_t media[N_TONOS];
	uint8_t a[N_ANILLO]; int p, n;          /* p: donde irá el siguiente */
	int32_t r[A_LAG - DE_LAG + 1];
	int seg, dentro, callado, largo, alto;  /* pasada suelta */
	struct { char id[5]; uint8_t n; uint32_t t; } v[N_VOTOS];
	uint32_t t;                             /* en pasos de 20 ms */
} s;
static uint16_t plano[A_LAG];

static const int16_t cuarto[17] = { 0, 1606, 3196, 4756, 6270, 7723, 9102, 10394, 11585, 12665, 13623, 14449, 15137, 15679, 16069, 16305, 16384 };
static int32_t seno(uint32_t f)
{
	uint32_t a = f >> 14 & 0xFFFFu;
	if (f >> 30 & 1u) a = 0x10000u - a;
	const uint32_t i = a >> 12;
	const int32_t v = i >= 16 ? 16384 : cuarto[i] + (int32_t)(((cuarto[i + 1] - cuarto[i]) * (int32_t)(a & 4095u)) >> 12);
	return f >> 31 ? -v : v;
}
static int32_t coseno(uint32_t f) { return seno(f + 0x40000000u); }
static uint8_t log2x8(uint32_t v)       /* 4 log2(v): 8 por cada doble de amplitud si v es potencia */
{
	int e = 0;
	uint32_t m = v;
	if (v < 2) return 0;
	while (m >= 256) { m >>= 1; e++; }
	while (m < 128) { m <<= 1; e--; }
	const int f = (int)(m - 128);           /* log2(1+x) ~ x + 0,344 x (1 - x) */
	const int r = 4 * (e + 7) * 128 + 4 * (f + f * (128 - f) * 44 / (128 * 128));
	return (uint8_t)(r / 128 > 255 ? 255 : r / 128);
}
void vorid_inicio(void)
{
	static const vorid_t nada = { "", VID_NADA, 0, 0, 0, 255, 0 };
	uint8_t *p = (uint8_t *)&s;
	for (unsigned i = 0; i < sizeof s; i++) p[i] = 0;
	vorid = nada;
}
static int igual(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void pon(char *d, const char *o) { int i = 0; for (; o[i] && i < 4; i++) d[i] = o[i]; d[i] = 0; }

/* Un tono, y no voz ni ruido: en su sitio hay bastante más que a 40 Hz o más de él, en promedio */
static int es_tono(void)
{
	uint64_t otros = 0; uint32_t m = 0, c = 0;
	for (uint32_t t = 0; t < N_TONOS; t++) if (s.media[t] > s.media[m]) m = t;
	for (uint32_t t = 0; t < N_TONOS; t++) if (t > m + 1 || t + 1 < m) { otros += s.media[t]; c++; }
	return (uint64_t)s.media[m] * 2 * c > otros * 3;
}
/* Una lectura: con la misma dos veces, separadas, ya no es casualidad */
static void vota(const char *id, int ppm, uint32_t espera)
{
	int k = -1, viejo = 0;
	if (!es_tono()) return;
	for (int i = 0; i < N_VOTOS; i++) { if (s.v[i].n && igual(s.v[i].id, id)) k = i; if (!s.v[i].n || (s.v[viejo].n && s.v[i].t < s.v[viejo].t)) viejo = i; }
	if (k < 0) { k = viejo; pon(s.v[k].id, id); s.v[k].n = 1; s.v[k].t = s.t; }
	else { if (s.t - s.v[k].t < espera) return; if (s.v[k].n < 99) s.v[k].n++; s.v[k].t = s.t; }        /* no es otra lectura: es casi la misma señal */
	/* se enseña la más votada; una lectura suelta no tapa a una segura */
	if (vorid.estado == VID_SEGURO && !igual(vorid.id, id) && s.v[k].n < 3) return;
	if (vorid.estado == VID_LEIDO && !igual(vorid.id, id) && s.v[k].n < vorid.veces) return;
	pon(vorid.id, id);
	vorid.veces = s.v[k].n; vorid.estado = s.v[k].n >= 2 ? VID_SEGURO : VID_LEIDO; vorid.ppm = (uint8_t)ppm; vorid.hace_s = 0; vorid.n++;
}

/* De la envolvente a letras. n muestras de 20 ms que empiezan y acaban en silencio; 0 si no es una identificación */
static int lee(uint16_t *e, int n, int esc, char id[5], int *ppm)       /* esc: por cuánto están multiplicadas */
{
	static const char morse[] = "ETIANMSURWDKGOHVF?L?PJBXCYZQ";
	uint8_t r[36];                  /* rachas: tono, silencio, tono... */
	int nr = 0, en = 0, c = 0;
	int32_t lo = 65535, hi = 0;
	uint16_t ant = e[0];
	for (int i = 1; i + 1 < n; i++) { const uint16_t x = e[i]; e[i] = (uint16_t)((ant + 2u * x + e[i + 1]) / 4u); ant = x; }
	for (int i = 0; i < n; i++) { if (e[i] < lo) lo = e[i]; if (e[i] > hi) hi = e[i]; }
	for (int v = 0; v < 6; v++) {   /* dos grupos: con tono y sin él */
		const int32_t m = (lo + hi) / 2;
		int32_t sa = 0, sb = 0, na = 0, nb = 0;
		for (int i = 0; i < n; i++) if (e[i] > m) { sa += e[i]; na++; } else { sb += e[i]; nb++; }
		if (!na || !nb) return 0;
		hi = sa / na; lo = sb / nb;
	}
	if (hi - lo < 5 * esc) return 0;
	const int32_t u = (lo + hi) / 2 > hi - 8 * esc ? (lo + hi) / 2 : hi - 8 * esc;  /* a media amplitud, para no alargar los puntos */
	for (int i = 0; i <= n; i++) {
		const int t = i < n && e[i] > u;
		if (t == en) { c++; continue; }
		if (nr || en) {
			if (nr == 0 && c < 4) { en = t; c = 1; continue; }      /* un pico antes de empezar */
			if (nr == 36 || c > 60) return 0;
			if (c < 3 && nr > 1) { nr--; c += r[nr]; en = t; continue; }    /* un pico o un hueco de menos de 60 ms no es nada */
			r[nr++] = (uint8_t)c;
		}
		en = t; c = 1;
	}
	if (!(nr & 1)) return 0;
	while (nr > 2 && r[nr - 1] < 4) nr -= 2;        /* o después de acabar */
	/* la velocidad que mejor explica las rachas: de 5,5 a 13 palabras por minuto */
	int mejor = 0; int32_t cm = 1 << 30;
	for (int d = 18; d <= 44; d++) {        /* cuartos de muestra por punto */
		int32_t k = 0;
		for (int i = 0; i < nr; i++) { const int x = 4 * r[i], a = x > d ? x - d : d - x, b = x > 3 * d ? x - 3 * d : 3 * d - x; k += (a < b ? a : b) * 256 / d; }
		if (k < cm) { cm = k; mejor = d; }
	}
	if (cm > nr * 85) return 0;
	int nl = 0, pt = 1, el = 0;
	for (int i = 0; i <= nr + 1; i += 2) {
		if (i && (i > nr - 1 || 4 * r[i - 1] > 2 * mejor)) {
			if (pt < 2 || pt - 2 >= (int)sizeof morse - 1 || morse[pt - 2] == '?' || nl == 4) return 0;
			id[nl++] = morse[pt - 2]; pt = 1;
		}
		if (i < nr) { pt = pt * 2 + (4 * r[i] > 2 * mejor); el++; if (pt > 31) return 0; }
	}
	id[nl] = 0;
	if (nl < 2 || el < 4) return 0;         /* EE, TE...: eso lo hace el ruido */
	*ppm = (240 + mejor / 2) / mejor;       /* 1200 ms / (d/4 · 20 ms) */
	return 1;
}
static uint8_t atras(int k) { int i = s.p - 1 - k; if (i < 0) i += N_ANILLO; return s.a[i]; }   /* hace k muestras */

static void suelta(void)        /* la pasada que acaba de terminar */
{
	char id[5]; int ppm;
	if (s.largo > A_LAG || s.largo < 40) return;
	/* con 2 s de lo de antes, por si el umbral se puso con la primera letra ya empezada; si no, sin ellos */
	for (int mas = 110; mas > 0; mas -= 100) {
		int n = s.largo + mas;
		if (n > s.n) n = s.n;
		if (n > A_LAG) n = A_LAG;
		for (int i = 0; i < n; i++) plano[i] = (uint16_t)(atras(n - 1 - i) * 4u);
		if (lee(plano, n, 4, id, &ppm)) { vota(id, ppm, 150); return; }
	}
}
static void superpone(void)
{
	char id[5]; int ppm;
	int32_t sx = 0, sxx = 0, sy = 0;
	if (s.n < N_CORR + A_LAG) return;
	for (int i = 0; i < N_CORR; i++) { const int32_t v = atras(i); sx += v; sxx += v * v; }
	const int32_t mx = sx / N_CORR, var = sxx - (int32_t)((int64_t)sx * sx / N_CORR);
	if (var < N_CORR) return;
	for (int i = 0; i < N_CORR; i++) sy += atras(i + DE_LAG);
	(void)mx;
	int L = 0; int32_t mejor = 0;
	for (int g = DE_LAG; g <= A_LAG; g++) {
		const int32_t cv = s.r[g - DE_LAG] - (int32_t)((int64_t)sx * sy / N_CORR);
		if (cv > mejor) { mejor = cv; L = g; }
		sy += atras(g + N_CORR) - atras(g);
	}
	if (!L || (int64_t)mejor * 100 < (int64_t)var * 24) return;
	const int k = s.n / L;                  /* repeticiones enteras: de 2 a 7 */
	for (int i = 0; i < L; i++) { uint32_t m = 0; for (int j = 0; j < k; j++) m += atras(L - 1 - i + j * L); plano[i] = (uint16_t)(m * 8u / (uint32_t)k); }
	/* que empiece en mitad del silencio: donde 1,6 s seguidos suman menos */
	uint32_t m = 0, mm; int en = 0;
	for (int i = 0; i < 80; i++) m += plano[i];
	mm = m;
	for (int i = 1; i < L; i++) { m += plano[(i + 79) % L]; m -= plano[i - 1]; if (m < mm) { mm = m; en = i; } }
	en = (en + 40) % L;
	/* girar sin otra copia: tres inversiones */
#define INV(a, b) for (int x_ = (a), y_ = (b) - 1; x_ < y_; x_++, y_--) { const uint16_t z_ = plano[x_]; plano[x_] = plano[y_]; plano[y_] = z_; }
	INV(0, en) INV(en, L) INV(0, L)
	if (lee(plano, L, 8, id, &ppm)) vota(id, ppm, 750);    /* de una a otra ha de cambiar medio anillo */
}
static void paso(uint8_t x)     /* cada 20 ms */
{
	/* autocorrelación: entra la pareja nueva y sale la que cumple 18 s */
	for (int g = DE_LAG; g <= A_LAG; g++) {
		if (s.n >= g) s.r[g - DE_LAG] += x * atras(g - 1);
		if (s.n >= N_CORR + g) s.r[g - DE_LAG] -= atras(N_CORR - 1) * atras(N_CORR + g - 1);
	}
	s.a[s.p] = x; s.p = (s.p + 1) % N_ANILLO;
	if (s.n < N_ANILLO) s.n++;
	s.t++;
	/* silencio de 1,4 s después de algo: ha pasado una identificación */
	if (s.t % 50 == 0) {
		uint16_t h[64] = { 0 };
		const int n = s.n < 600 ? s.n : 600;
		int k = 0, i = 63;
		for (int j = 0; j < n; j++) h[atras(j) >> 2]++;
		while (i > 0 && (k += h[i]) < n / 12) i--;
		int j = 0; k = 0;
		while (j < 63 && (k += h[j]) < n / 3) j++;
		s.alto = i - j > 1 ? 2 * (i + j) + 2 : 256;     /* a medio camino entre lo callado y el tono */
	}
	if (x > s.alto && s.alto) { if (!s.dentro) { s.dentro = 1; s.largo = 0; } s.callado = 0; }
	if (s.dentro) { s.largo++; if (++s.callado >= 70) { suelta(); s.dentro = 0; } if (s.largo > A_LAG) s.dentro = 0; }
	if (s.t % 50 == 25) { superpone(); if (vorid.hace_s < 255) vorid.hace_s++; }
	if (vorid.hace_s > 60 && vorid.estado != VID_NADA && vorid.hace_s < 255) { vorid.estado = VID_NADA; vorid.veces = 0; vorid.id[0] = 0; for (int i = 0; i < N_VOTOS; i++) s.v[i].n = 0; }
}
void vorid_muestras(const int16_t *x, int n)
{
	for (int j = 0; j < n; j++) {
		s.i += (x[j] * coseno(s.fase)) >> 14; s.q -= (x[j] * seno(s.fase)) >> 14;
		s.fase += (uint32_t)(1020ull * 4294967296ull / 8000u);
		if (++s.k < 40) continue;
		s.k = 0;
		s.bi[s.nb & 7] = s.i; s.bq[s.nb & 7] = s.q; s.i = s.q = 0;
		if (++s.nb & 3) continue;
		int mejor = 0;
		uint32_t pot[N_TONOS];
		for (int t = 0; t < N_TONOS; t++) {
			int64_t a = 0, b = 0;
			for (uint32_t k = 0; k < 8; k++) {      /* 20 Hz por tono: 0,1 vueltas cada 5 ms */
				const uint32_t f = (uint32_t)(t - 3) * (uint32_t)(4294967296ull / 10u) * k, w = (s.nb + k) & 7u;
				const int64_t c = coseno(f), d = seno(f);
				a += s.bi[w] * c + s.bq[w] * d; b += s.bq[w] * c - s.bi[w] * d;
			}
			a >>= 14; b >>= 14;
			const uint64_t p = (uint64_t)(a * a + b * b) >> 12;     /* 320 muestras de 32767: cabe */
			pot[t] = p > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)p;
			s.media[t] += (pot[t] >> 9) - (s.media[t] >> 9);        /* unos 10 s */
			if (s.media[t] > s.media[mejor]) mejor = t;
		}
		vorid.desvio = (int8_t)((mejor - 3) * 20);
		paso(log2x8(pot[mejor]));
	}
}
