/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "vor.h"

/* 24 000 -> mezcla a 9960 Hz -> media triple de 10 -> 2400 por segundo -> discriminador -> 30 Hz en bloques de 0,1 s.
 * El tono variable entra directo en su bloque de 0,1 s. El radial es la diferencia de fase entre los dos bloques: un error
 * del reloj de muestreo gira los dos a la vez y no la cambia. */
#define DEC 10
#define BLOQUE (VOR_FS / 10)
#define MEDIA 20                /* bloques que se recuerdan: 2 s */
/* La referencia sale tarde: 13,5 muestras la media triple y 5 el discriminador. A 30 Hz, 0,45° por muestra */
#define RETRASO10 83

vor_t vor;
static int ajuste10;
static struct {
	uint32_t f_sub, f_30;           /* fases, 2^32 por vuelta */
	int32_t dc;
	int32_t i1, i2, i3, q1, q2, q3, ci1, ci2, ci3, cq1, cq2, cq3;    /* media triple (CIC) */
	int32_t zi, zq;                 /* la muestra anterior del discriminador */
	int k10, k;                     /* dentro del grupo de 10 y del bloque */
	int64_t vi, vq, ri, rq;         /* los dos fasores de 30 Hz */
	uint32_t suma_sub;
	int32_t hi[MEDIA], hq[MEDIA];   /* referencia x variable conjugado, normalizado */
	int32_t a30[MEDIA], a99[MEDIA], aref[MEDIA];
	int h, nh;
	int32_t y1, y2, x1, x2;         /* resonador de 1020 Hz */
	int k3, nid;
	int16_t id[40];
} s;

/* un cuarto de seno, 64 pasos, Q14; se interpola */
static const int16_t cuarto[65] = { 0, 402, 804, 1205, 1606, 2006, 2404, 2801, 3196, 3590, 3981, 4370, 4756, 5139, 5520, 5897, 6270, 6639, 7005, 7366, 7723, 8076,
	8423, 8765, 9102, 9434, 9760, 10080, 10394, 10702, 11003, 11297, 11585, 11866, 12140, 12406, 12665, 12916, 13160, 13395, 13623, 13842, 14053, 14256, 14449,
	14635, 14811, 14978, 15137, 15286, 15426, 15557, 15679, 15791, 15893, 15986, 16069, 16143, 16207, 16261, 16305, 16340, 16364, 16379, 16384 };
static int32_t seno(uint32_t f)
{
	uint32_t a = f >> 14 & 0xFFFFu;         /* 16 bits dentro del cuarto */
	const uint32_t c = f >> 30;
	if (c & 1u) a = 0x10000u - a;
	const uint32_t i = a >> 10;
	const int32_t v = i >= 64 ? 16384 : cuarto[i] + (int32_t)(((cuarto[i + 1] - cuarto[i]) * (int32_t)(a & 1023u)) >> 10);
	return c & 2u ? -v : v;
}
static int32_t coseno(uint32_t f) { return seno(f + 0x40000000u); }
static uint32_t raiz(uint64_t v) { uint64_t r = 0, b = 1ull << 62; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (uint32_t)r; }
/* ángulo de (x, y), 65536 por vuelta; CORDIC de 14 pasos */
static int32_t angulo(int64_t x, int64_t y)
{
	static const int16_t at[14] = { 8192, 4836, 2555, 1297, 651, 326, 163, 81, 41, 20, 10, 5, 3, 1 };
	int64_t m = (x < 0 ? -x : x) | (y < 0 ? -y : y);
	int32_t a = 0;
	if (!m) return 0;
	while (m >= 1 << 28) { x /= 2; y /= 2; m >>= 1; }
	while (m < 1 << 26) { x *= 2; y *= 2; m <<= 1; }
	int32_t p = (int32_t)x, q = (int32_t)y;
	if (p < 0) { p = -p; q = -q; a = 32768; }
	for (int i = 0; i < 14; i++) { const int32_t o = p; if (q > 0) { p += q >> i; q -= o >> i; a += at[i]; } else { p -= q >> i; q += o >> i; a -= at[i]; } }
	return ((a + 32768) & 65535) - 32768;
}

void vor_ajuste(int d) { ajuste10 = d % 3600; }
void vor_inicio(void)
{
	static const vor_t nada = { -1, VOR_NADA, 0, 0, 0, 0 };
	uint8_t *p = (uint8_t *)&s;
	for (unsigned i = 0; i < sizeof s; i++) p[i] = 0;
	vor = nada;
}
int vor_al(void) { return vor.radial10 < 0 ? -1 : (vor.radial10 + 1800) % 3600; }

static void mide(void)
{
	int64_t si = 0, sq = 0;
	int64_t a = 0, b = 0, r = 0, m = 0;
	for (int i = 0; i < s.nh; i++) { si += s.hi[i]; sq += s.hq[i]; m += (int64_t)raiz((uint64_t)((int64_t)s.hi[i] * s.hi[i] + (int64_t)s.hq[i] * s.hq[i])); a += s.a30[i]; b += s.a99[i]; r += s.aref[i]; }
	a /= s.nh; b /= s.nh; r /= s.nh;
	const int c = m ? (int)(100 * (int64_t)raiz((uint64_t)(si * si + sq * sq)) / m) : 0;
	int g = ((angulo(si, sq) * 3600 + 32768) >> 16) + RETRASO10 - ajuste10;
	g = (g % 3600 + 3600) % 3600;
	vor.nivel30 = (int16_t)(a > 32767 ? 32767 : a); vor.nivel9960 = (int16_t)(b > 32767 ? 32767 : b);
	vor.calidad = (uint8_t)c;
	/* r es la excursión de los 30 Hz de la referencia en Hz: en una emisora, 480 */
	if (a < 40 && b < 40) vor.estado = VOR_NADA;
	else if (b < 25 || b * 12 < a || r < 330 || r > 640) vor.estado = VOR_SIN_9960;
	else if (a < 25 || a * 12 < b) vor.estado = VOR_SIN_30;
	else vor.estado = c >= 90 && s.nh >= 10 ? VOR_BIEN : VOR_DUDOSO;
	vor.radial10 = (int16_t)(vor.estado == VOR_BIEN ? g : -1);
	vor.n++;
}
static void bloque(void)
{
	/* amplitudes: el fasor suma BLOQUE * A / 2 * 2^14 */
	const uint32_t av = raiz((uint64_t)((s.vi >> 8) * (s.vi >> 8) + (s.vq >> 8) * (s.vq >> 8))), ar = raiz((uint64_t)((s.ri >> 4) * (s.ri >> 4) + (s.rq >> 4) * (s.rq >> 4)));
	const int32_t f = angulo(s.ri, s.rq) - angulo(s.vi, s.vq);
	const uint32_t u = (uint32_t)f << 16;
	s.a30[s.h] = (int32_t)(av / (BLOQUE / 2 * 64));
	s.a99[s.h] = (int32_t)(s.suma_sub / (BLOQUE / DEC));
	s.aref[s.h] = (int32_t)((uint64_t)ar * 2400u / ((BLOQUE / DEC / 2) * 1024u) / 65536u);   /* de vueltas por muestra a Hz */
	s.hi[s.h] = coseno(u); s.hq[s.h] = seno(u);
	s.h = (s.h + 1) % MEDIA;
	if (s.nh < MEDIA) s.nh++;
	s.vi = s.vq = s.ri = s.rq = 0; s.suma_sub = 0;
	if (s.h % 5 == 0) mide();
}
/* paso banda de 1020 Hz y 120 Hz de ancho, de segundo orden; salida entre 3 */
static void identificacion(int32_t v, void (*id)(const int16_t *, int))
{
	const int32_t y = (int32_t)(((int64_t)(v - s.x2) * (16342 * 256) + (int64_t)s.y1 * 1991049 - (int64_t)s.y2 * 1015893) >> 20);
	s.x2 = s.x1; s.x1 = v; s.y2 = s.y1; s.y1 = y;
	if (++s.k3 < 3) return;
	s.k3 = 0;
	const int32_t o = y >> 8;
	s.id[s.nid++] = (int16_t)(o > 32767 ? 32767 : o < -32768 ? -32768 : o);
	if (s.nid == 40) { s.nid = 0; id(s.id, 40); }
}
void vor_muestras(const int16_t *x, int n, void (*id)(const int16_t *, int))
{
	for (int j = 0; j < n; j++) {
		const int32_t v = x[j];
		if (id) identificacion(v, id);
		const int32_t c3 = coseno(s.f_30), s3 = seno(s.f_30);
		/* exp(-jwt): la fase del fasor es la del tono respecto al coseno */
		s.vi += v * c3; s.vq -= v * s3;
		/* la subportadora a cero; sin el escalón de continua que dejaría un ADC */
		s.dc += (v * 256 - s.dc) / 64;
		const int32_t w = v - s.dc / 256;
		const int32_t mi = (w * (coseno(s.f_sub) >> 4)) >> 10, mq = -((w * (seno(s.f_sub) >> 4)) >> 10);
		s.f_sub += (uint32_t)(9960ull * 4294967296ull / VOR_FS);
		/* integradores: se desbordan y no importa, la resta lo deshace */
		s.i1 = (int32_t)((uint32_t)s.i1 + (uint32_t)mi); s.i2 = (int32_t)((uint32_t)s.i2 + (uint32_t)s.i1); s.i3 = (int32_t)((uint32_t)s.i3 + (uint32_t)s.i2);
		s.q1 = (int32_t)((uint32_t)s.q1 + (uint32_t)mq); s.q2 = (int32_t)((uint32_t)s.q2 + (uint32_t)s.q1); s.q3 = (int32_t)((uint32_t)s.q3 + (uint32_t)s.q2);
		if (++s.k10 == DEC) {
			s.k10 = 0;
#define PEINE(e, a, b, c, o) uint32_t o = (uint32_t)(e), o##1 = o - (uint32_t)(a); a = (int32_t)o; const uint32_t o##2 = o##1 - (uint32_t)(b); b = (int32_t)o##1; const int32_t o##3 = (int32_t)(o##2 - (uint32_t)(c)); c = (int32_t)o##2;
			PEINE(s.i3, s.ci1, s.ci2, s.ci3, a) PEINE(s.q3, s.cq1, s.cq2, s.cq3, b)
			/* entre 1000, y la mitad de la amplitud: hasta 16384 */
			const int32_t zi = a3 / 1000, zq = b3 / 1000;
			const int32_t d = angulo((int64_t)zi * s.zi + (int64_t)zq * s.zq, (int64_t)zq * s.zi - (int64_t)zi * s.zq);
			s.zi = zi; s.zq = zq;
			s.ri += (int64_t)d * c3; s.rq -= (int64_t)d * s3;
			s.suma_sub += raiz((uint64_t)((int64_t)zi * zi + (int64_t)zq * zq)) * 20u / 9u;        /* y lo que pierde la media triple a ±480 Hz */
		}
		s.f_30 += (uint32_t)(30ull * 4294967296ull / VOR_FS);
		if (++s.k == BLOQUE) { s.k = 0; bloque(); }
	}
}
