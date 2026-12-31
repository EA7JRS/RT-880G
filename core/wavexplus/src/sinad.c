// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the SINAD meter (sinad.h)
#include "sinad.h"

// O.41 psophometric weighting at 8 kHz: three biquads, Q14 (b0 b1 b2 a1 a2; a0 = 1), fitted to the O.41 table from
// 50 to 3500 Hz (largest error 0.3 dB, at 1 kHz: +0.7 dB for the table's +1.0)
static const int32_t o41[3][5] = {
	{ 13322, -26881, 13573, -28326, 12836 },
	{ -1289, 27278, -1250, 10023, 1979 },
	{ 3885, 1699, -5584, -18044, 7840 },
};
// cos(2·pi·k/8) in Q30: Q14 (11585 for 0.7071) left 2e-5 of the tone in the remainder, which read as noise from 35 dB up
static const int32_t cos8[8] = { 1073741824, 759250125, 0, -759250125, -1073741824, -759250125, 0, 759250125 };

typedef struct { int64_t s1, s2, i, q; } acc_t;
static struct { acc_t x, y; int32_t z[3][4]; uint32_t n; } m;

void sinad_reset(void) { uint8_t *p = (uint8_t *)&m; for (unsigned k = 0; k < sizeof m; k++) p[k] = 0; }

static int32_t weigh(int32_t v)
{
	for (int b = 0; b < 3; b++) {		// direct form I: z = x[n-1], x[n-2], y[n-1], y[n-2]
		int32_t *z = m.z[b];
		int64_t a = (int64_t)o41[b][0] * v + (int64_t)o41[b][1] * z[0] + (int64_t)o41[b][2] * z[1]
			  - (int64_t)o41[b][3] * z[2] - (int64_t)o41[b][4] * z[3];
		int32_t out = (int32_t)(a >> 14);
		z[1] = z[0]; z[0] = v; z[3] = z[2]; z[2] = out;
		v = out;
	}
	return v;
}
static void add(acc_t *a, int32_t v, unsigned k)
{
	a->s1 += v; a->s2 += (int64_t)v * v;
	a->i += (int64_t)v * cos8[k & 7]; a->q += (int64_t)v * cos8[(k + 6) & 7];	// sin = cos shifted a quarter
}
// 2^16 · log2(x), x > 0
static int64_t log2_16(uint64_t x)
{
	int e = 63; while (!(x >> e)) e--;
	uint64_t f = e >= 31 ? x >> (e - 31) : x << (31 - e);	// mantissa in [2^31, 2^32)
	int64_t r = (int64_t)e << 16;
	for (int b = 15; b >= 0; b--) {	// squaring: each step one bit of the fraction
		f = (f * f) >> 31;
		if (f >= (1ull << 32)) { f >>= 1; r += 1 << b; }
	}
	return r;
}
int32_t sinad_db10(uint64_t num, uint64_t den)
{
	// 10·log10(a/b) = 10·log10(2)·log2(a/b); in tenths: 100·0.30103 = 30.103
	int64_t d = log2_16(num) - log2_16(den);
	return (int32_t)((d * 30103 + (d >= 0 ? 1 : -1) * (int64_t)500 * 65536) / ((int64_t)1000 * 65536));
}
static int32_t ratio10(const acc_t *a, uint32_t n, int32_t *pct)
{
	int64_t pt = a->s2 - a->s1 * a->s1 / (int64_t)n;		// N · total power (no DC)
	int64_t i = a->i >> 30, q = a->q >> 30;	// (|x|·2^30·8000 < 2^63)
	int64_t pf = 2 * (i * i + q * q) / (int64_t)n;			// N · the 1 kHz tone's power
	if (pt <= 0) { if (pct) *pct = 0; return 0; }
	if (pf > pt) pf = pt;
	if (pct) *pct = (int32_t)(pf * 100 / pt);
	int64_t rest = pt - pf; if (rest < 1) rest = 1;
	return sinad_db10((uint64_t)pt, (uint64_t)rest);
}
static uint32_t isqrt(uint64_t v) { uint64_t r = 0, b = 1ull << 62; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (uint32_t)r; }

int sinad_feed(const int16_t *x, int n, sinad_res_t *r)
{
	int done = 0;
	for (int k = 0; k < n; k++) {
		unsigned ph = m.n & 7;
		add(&m.x, x[k], ph);
		add(&m.y, weigh(x[k]), ph);
		if (++m.n == SINAD_N) {
			int32_t pct;
			r->sinad10 = ratio10(&m.x, SINAD_N, &pct);
			r->tone_pct = pct;
			r->psof10 = ratio10(&m.y, SINAD_N, 0);
			int64_t pt = m.x.s2 - m.x.s1 * m.x.s1 / SINAD_N;
			r->rms = (int32_t)isqrt((uint64_t)(pt > 0 ? pt : 0) / SINAD_N);
			m.x = (acc_t){ 0, 0, 0, 0 }; m.y = (acc_t){ 0, 0, 0, 0 }; m.n = 0;	// the filter keeps its state
			done = 1;
		}
	}
	return done;
}
