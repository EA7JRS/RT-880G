/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "dschf.h"
#include <string.h>
#include "dsc.h"

const uint32_t dschf_hz[DSCHF_N] = { 2187500u, 4207500u, 6312000u, 8414500u, 12577000u, 16804500u };
dschf_stats_t dschf_stats;

#define NW 80                   /* muestras por bit: 8000 / 100 */
#define SPB (NW * 256)
#define SEPARA 85               /* la mitad de los 170 Hz */

static const int16_t sintab[64] = { 0,1606,3196,4756,6270,7723,9102,10393,11585,12664,13622,14449,15136,15678,16068,16304,16383,16304,16068,15678,15136,14449,13622,12664,11585,10393,9102,7723,6270,4756,3196,1606,0,-1606,-3196,-4756,-6270,-7723,-9102,-10393,-11585,-12664,-13622,-14449,-15136,-15678,-16068,-16304,-16383,-16304,-16068,-15678,-15136,-14449,-13622,-12664,-11585,-10393,-9102,-7723,-6270,-4756,-3196,-1606 };
#define SIN(p) sintab[((p) >> 26) & 63]
#define COS(p) sintab[(((p) >> 26) + 16) & 63]

enum { S_PHASING, S_FILL_DX, S_FILL_RX, S_DX, S_RX, S_DX_EOS, S_RX_EOS, S_DONE };
static const uint8_t expected[9] = { 110, 125, 109, 125, 108, 125, 107, 125, 106 };
static uint32_t ph_pat[10]; static uint8_t ph_off[10];

typedef struct {                /* los símbolos de una llamada, con la diversidad en el tiempo (DX y RX) */
	uint8_t state, phase_idx, idx, nb, errors;
	int16_t buf[3], soft_buf[3][10];
	uint8_t hard[DSC_MAXSYM + 2], bytes[DSC_MAXSYM + 2], weak[DSC_MAXSYM + 2];
} sy_t;
typedef struct {                /* un demodulador: f1 es el tono del 1 (Y) */
	int32_t re1[NW], im1[NW], re0[NW], im0[NW], sr1, si1, sr0, si0, env1, env0, cc;
	uint32_t ph1, ph0, w1, w0, bits, count;
	uint8_t pos, data, got_sop, bit_count, ph_err, al_reves;
	int16_t soft[10];
	sy_t sy;
} rx_t;
static rx_t rx[2];
static uint32_t ahora_s, ultima_s, ultima_clave;

static int ones7(int v) { int n = 0; for (int i = 0; i < 7; i++) n += (v >> i) & 1; return n; }
static int32_t metric(int sym, const int32_t *soft)
{
	int zeros = 7 - ones7(sym); int32_t m = 0;
	for (int i = 0; i < 7; i++) m += (sym >> i) & 1 ? soft[i] : -soft[i];
	for (int i = 0; i < 3; i++) m += (zeros >> (2 - i)) & 1 ? soft[7 + i] : -soft[7 + i];
	return m;
}
static void sy_init(sy_t *sy, int offset) { sy->state = offset ? S_PHASING : S_FILL_DX; sy->phase_idx = (uint8_t)offset; sy->idx = 0; sy->errors = 0; sy->nb = 0; }
static int select_sym(sy_t *sy, int dx, int rs_, const int16_t *ds, const int16_t *rs)
{
	int s;
	if (dx != -1) { s = dx; if (dx != rs_) sy->errors++; } else if (rs_ != -1) { s = rs_; sy->errors++; } else { s = -1; sy->errors += 2; }
	if (sy->nb >= DSC_MAXSYM + 2) return s;
	sy->hard[sy->nb] = (uint8_t)(s < 0 ? 0xFF : s);
	int32_t comb[10], scale = 0;
	for (int i = 0; i < 10; i++) { comb[i] = ds[i] + rs[i]; scale += comb[i] < 0 ? -comb[i] : comb[i]; }
	int best = 0; int32_t bm = -0x7FFFFFFF, nm = -0x7FFFFFFF;
	for (int c = 0; c < 128; c++) { int32_t m = metric(c, comb); if (m > bm) { nm = bm; bm = m; best = c; } else if (m > nm) nm = m; }
	if (dx == -1 || dx != rs_) s = best;
	sy->weak[sy->nb] = (uint8_t)(scale <= 0 || s != best || 10 * (bm - nm) < scale);
	sy->bytes[sy->nb++] = (uint8_t)s;
	return s;
}
static void erase_weak(sy_t *sy)        /* con más de un símbolo dudoso, una combinación mala podría pasar el ECC */
{
	int w = 0; for (int i = 0; i < sy->nb; i++) w += sy->weak[i];
	if (w > 1) for (int i = 0; i < sy->nb; i++) if (sy->weak[i]) sy->bytes[i] = 0xFF;
}
static int sy_feed(sy_t *sy, const int16_t *soft)
{
	int w = 0;
	for (int i = 0; i < 10; i++) w = (w << 1) | (soft[i] > 0);
	int sym = dsc_symbol_of(w);
	switch (sy->state) {
	case S_PHASING: if (sym != expected[9 - sy->phase_idx]) sy->errors++; if (--sy->phase_idx == 0) sy->state = S_FILL_DX; break;
	case S_FILL_DX:
		memcpy(sy->soft_buf[sy->idx], soft, sizeof sy->soft_buf[0]); sy->buf[sy->idx++] = (int16_t)sym;
		if (sy->idx == 3) { sy->state = S_RX; sy->idx = 0; } else sy->state = S_FILL_RX;
		break;
	case S_FILL_RX: if ((sy->idx == 1 && sym != 105) || (sy->idx == 2 && sym != 104)) sy->errors++; sy->state = S_FILL_DX; break;
	case S_RX: {
		int a = select_sym(sy, sy->buf[sy->idx], sym, sy->soft_buf[sy->idx], soft);
		sy->state = a == DSC_EOS || a == DSC_EOS_REQ || a == DSC_EOS_ACK ? S_DX_EOS : S_DX;
		if (sy->nb > 40) { sy->state = S_DONE; erase_weak(sy); return 1; }
		break; }
	case S_DX: case S_DX_EOS:
		memcpy(sy->soft_buf[sy->idx], soft, sizeof sy->soft_buf[0]); sy->buf[sy->idx] = (int16_t)sym; sy->idx = (uint8_t)((sy->idx + 1) % 3);
		sy->state = sy->state == S_DX ? S_RX : S_RX_EOS;
		break;
	case S_RX_EOS: select_sym(sy, sy->buf[sy->idx], sym, sy->soft_buf[sy->idx], soft); sy->state = S_DONE; erase_weak(sy); return 1;
	}
	return 0;
}
static void sy_done(const rx_t *r)      /* la copia dura si da una llamada buena, o la blanda si es la que la da */
{
	const sy_t *sy = &r->sy;
	dsc_call_t c;
	const uint8_t *m = 0;
	if (dsc_parse(sy->hard, sy->nb, &c)) m = sy->hard;
	else if (dsc_parse(sy->bytes, sy->nb, &c)) m = sy->bytes;
	if (!m) { dschf_stats.malas++; return; }
	uint32_t clave = 2166136261u;
	for (int i = 0; i < sy->nb; i++) { clave ^= m[i]; clave *= 16777619u; }
	if (clave == ultima_clave && ahora_s - ultima_s < 5) return;    /* la misma, de la otra polaridad */
	ultima_clave = clave; ultima_s = ahora_s;
	dschf_stats.llamadas++;
	if (r->al_reves) dschf_stats.al_reves++;
	dsc_inject(m, sy->nb);
}
static int pop32(uint32_t v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
static void bit(rx_t *r, int16_t s)
{
	r->bits = (r->bits << 1) | (s > 0);
	if (r->got_sop && r->bit_count < 10) r->soft[r->bit_count] = s;
	r->bit_count++;
	if (r->got_sop && (r->sy.state != S_PHASING || r->ph_err)) {
		uint32_t pat = r->bits & 0x3FFFFFFF;
		for (int k = 0; k < 10; k++) if (pat == ph_pat[k]) { sy_init(&r->sy, ph_off[k]); r->ph_err = 0; r->bit_count = 0; return; }
	}
	if (!r->got_sop) {
		if (r->bit_count == 30) {
			r->bit_count--;
			uint32_t pat = r->bits & 0x3FFFFFFF;
			int best = -1, be = 3;
			for (int k = 0; k < 10; k++) { int e = pop32(pat ^ ph_pat[k]); if (e < be) { be = e; best = k; } }
			if (best >= 0) { sy_init(&r->sy, ph_off[best]); r->ph_err = (uint8_t)be; r->got_sop = 1; r->bit_count = 0; }
		}
	} else if (r->bit_count == 10) {
		r->bit_count = 0;
		if (sy_feed(&r->sy, r->soft)) { sy_done(r); r->got_sop = 0; r->bits = 0; r->bit_count = 0; r->ph_err = 0; }
	}
}
static int32_t mag(int32_t a, int32_t b) { if (a < 0) a = -a; if (b < 0) b = -b; return a > b ? a + (b * 3 >> 3) : b + (a * 3 >> 3); }
static uint32_t paso(int hz) { return (uint32_t)((double)hz * 4294967296.0 / 8000.0); }
void dschf_inicio(int centro)
{
	static const uint8_t seq[13] = { 125, 111, 125, 110, 125, 109, 125, 108, 125, 107, 125, 106, 105 };
	for (int k = 0; k < 10; k++) {
		uint32_t w = 0;
		for (int j = 0; j < 3; j++) w = (w << 10) | (uint32_t)dsc_codeword(seq[k + j]);
		ph_pat[k] = w; ph_off[k] = (uint8_t)(9 - k);
	}
	memset(rx, 0, sizeof rx);
	for (int k = 0; k < 2; k++) {
		rx_t *r = &rx[k];
		r->cc = -SPB / 2; r->al_reves = (uint8_t)k;
		r->w1 = paso(k ? centro + SEPARA : centro - SEPARA);    /* el 1 (Y) en el tono bajo; al revés, en el alto */
		r->w0 = paso(k ? centro - SEPARA : centro + SEPARA);
	}
	ultima_clave = 0; ultima_s = 0;
}
void dschf_segundo(uint32_t s) { ahora_s = s; }
int dschf_ocupado(void) { return rx[0].got_sop || rx[1].got_sop; }
static void muestra(rx_t *r, int32_t v)
{
	int32_t a1 = v * COS(r->ph1) >> 8, b1 = -v * SIN(r->ph1) >> 8, a0 = v * COS(r->ph0) >> 8, b0 = -v * SIN(r->ph0) >> 8;
	r->ph1 += r->w1; r->ph0 += r->w0;
	r->sr1 += a1 - r->re1[r->pos]; r->si1 += b1 - r->im1[r->pos]; r->sr0 += a0 - r->re0[r->pos]; r->si0 += b0 - r->im0[r->pos];
	r->re1[r->pos] = a1; r->im1[r->pos] = b1; r->re0[r->pos] = a0; r->im0[r->pos] = b0;
	if (++r->pos == NW) r->pos = 0;
	if (r->count < NW) { r->count++; return; }
	int32_t l1 = mag(r->sr1, r->si1), l0 = mag(r->sr0, r->si0);
	r->env1 += l1 > r->env1 ? (l1 - r->env1) / 20 : (l1 - r->env1) / 1280;     /* sube en un cuarto de bit, baja en dieciséis */
	r->env0 += l0 > r->env0 ? (l0 - r->env0) / 20 : (l0 - r->env0) / 1280;
	int32_t dd = (l1 - r->env1 / 2) - (l0 - r->env0 / 2);
	int32_t den = ((r->env1 >> 1) + (r->env0 >> 1)) / 2048 + 1, sv = dd / den;
	if (sv > 32767) sv = 32767; else if (sv < -32767) sv = -32767;
	uint8_t prev = r->data;
	r->data = dd > 0;
	if (r->data != prev) r->cc -= r->cc * (r->got_sop ? 13 : 51) / 256;
	r->cc += 256;
	if (r->cc >= SPB / 2 - 256) { bit(r, (int16_t)sv); r->cc -= SPB; }
}
void dschf_muestras(const int16_t *x, int n)
{
	if (!rx[0].w1) dschf_inicio(DSCHF_AUDIO);
	for (int i = 0; i < n; i++) { muestra(&rx[0], x[i]); muestra(&rx[1], x[i]); }
}
