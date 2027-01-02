// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: FM signalling, integer arithmetic.
//  DTMF decode: Goertzel at the eight tones over 205-sample blocks (25.6 ms); a digit is one low and one high tone
//  each well over the other tones of its group and over the block's energy share, twist within 8 dB, the same digit
//  in two blocks running, then a gap before the next.
//  MDC-1200 (format as in DM32-nxdn-p25's mdc1200.c; three bit clocks, EA7JRS): 1200 baud, mark 1200 Hz / space 1800 Hz differential; preamble
//  0x55, sync 07 09 2A 44 6F, 112 data bits interleaved 16 deep; 7 bytes (op, arg, unit, CRC-16 0x8408 inverted, 0)
//  and their parity (the bit and the bits 2, 5 and 6 before it).
//  Morse: 6 Goertzel bins (500..1000 Hz, 10 ms blocks) with tonality check, hysteresis, debounce and Q3 dot tracking.
#include "analog.h"
#include "mini.h"
#include "board.h"

an_heard_t an_heard;
static void cw_reset(void);
static void elt_reset(void);
void an_clear(void) { memset(&an_heard, 0, sizeof an_heard); cw_reset(); elt_reset(); }

// ---- Goertzel (Q14 coefficients: 2 cos(2 pi f / 8000)) ----
static int16_t coef(uint16_t f)
{
	static const struct { uint16_t f; int16_t c; } t[] = {
		{ 697, 27980 }, { 770, 26956 }, { 852, 25701 }, { 941, 24219 }, { 1209, 19073 }, { 1336, 16325 }, { 1477, 13085 }, { 1633, 9315 }, { 1200, 19261 }, { 1800, 5126 }, { 500, 30274 }, { 600, 29197 }, { 700, 27939 }, { 800, 26510 }, { 900, 24917 }, { 1000, 23170 }, { 1020, 22804 }, { 1050, 22243 },
		{ 200, 32366 }, { 300, 31864 }, { 400, 31166 }, { 1100, 21281 }, { 1300, 17121 },	// EA7JRS: so the CW decoder bins can follow the CW pitch (300..1000 Hz)
		{ 970, 23710 }, { 995, 23261 }, { 1045, 22337 }, { 1070, 21862 },	// EA7JRS: around the 1020 Hz VOR / ILS ident
		{ 250, 32138 }, { 350, 31538 }, { 450, 30743 }, { 550, 29758 }, { 650, 28590 }, { 750, 27246 }, { 850, 25733 }, { 950, 24062 }, { 1150, 20286 }, { 1250, 18205 },	// EA7JRS: and the CW pitches that end in 50
	};
	for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) if (t[i].f == f) return t[i].c;
	return 0;
}
typedef struct { int32_t s1, s2; int16_t c; } gz_t;
static inline void gz_step(gz_t *g, int32_t x) { int32_t s = x + (int32_t)(((int64_t)g->c * g->s1) >> 14) - g->s2; g->s2 = g->s1; g->s1 = s; }
static int64_t gz_pow(gz_t *g)
{
	int64_t a = g->s1, b = g->s2;
	int64_t p = a * a + b * b - ((a * b * g->c) >> 14);
	g->s1 = g->s2 = 0;
	return p < 0 ? 0 : p;
}

// ---- DTMF ----
static const uint16_t dt_f[8] = { 697, 770, 852, 941, 1209, 1336, 1477, 1633 };
static const char dt_key[4][4] = { { '1', '2', '3', 'A' }, { '4', '5', '6', 'B' }, { '7', '8', '9', 'C' }, { '*', '0', '#', 'D' } };
static gz_t dt[8];
static int dt_n, dt_ready;
static int64_t dt_e;
static char dt_last, dt_cand;
static int dt_gap;

int dtmf_pair(char key, uint16_t *low, uint16_t *high)
{
	for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++)
		if (dt_key[r][c] == key) { *low = dt_f[r]; *high = dt_f[4 + c]; return 1; }
	return 0;
}

static void dtmf_block(void)
{
	int64_t p[8];
	for (int i = 0; i < 8; i++) p[i] = gz_pow(&dt[i]);
	int lo = 0, hi = 4;
	for (int i = 1; i < 4; i++) if (p[i] > p[lo]) lo = i;
	for (int i = 5; i < 8; i++) if (p[i] > p[hi]) hi = i;
	int ok = p[lo] > 0 && p[hi] > 0;
	for (int i = 0; i < 4 && ok; i++) if (i != lo && p[i] * 8 > p[lo]) ok = 0;		// 9 dB over the rest of the group
	for (int i = 4; i < 8 && ok; i++) if (i != hi && p[i] * 8 > p[hi]) ok = 0;
	if (ok && (p[lo] > p[hi] * 6 || p[hi] > p[lo] * 6)) ok = 0;			// twist within ~8 dB
	// the two tones carry most of the block: their power against the energy (Goertzel power ~ N^2 A^2 / 4)
	if (ok && (p[lo] + p[hi]) * 4 < dt_e * 205) ok = 0;		// at least half of it
	char k = ok ? dt_key[lo][hi - 4] : 0;
	if (k && k == dt_cand) {
		if (k != dt_last) {
			int n = (int)strlen(an_heard.dtmf);
			if (n >= (int)sizeof an_heard.dtmf - 1) { memmove(an_heard.dtmf, an_heard.dtmf + 1, (size_t)n); n--; }
			an_heard.dtmf[n] = k; an_heard.dtmf[n + 1] = 0;
			an_heard.dtmf_count++; an_heard.seq++;
			dt_last = k;
		}
		dt_gap = 0;
	} else if (!k && ++dt_gap >= 2) dt_last = 0;					// a pause: the same digit may come again
	dt_cand = k;
}

// ---- MDC-1200 ----
static const uint8_t mdc_sync[5] = { 0x07, 0x09, 0x2A, 0x44, 0x6F };
static uint16_t mdc_crc(const uint8_t *p, int n)
{
	uint16_t c = 0;
	while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = (uint16_t)((c >> 1) ^ ((c & 1) ? 0x8408u : 0)); }
	return (uint16_t)~c;
}
static void mdc_data(uint8_t op, uint8_t arg, uint16_t unit, uint8_t d[14])
{
	d[0] = op; d[1] = arg; d[2] = (uint8_t)(unit >> 8); d[3] = (uint8_t)unit;
	uint16_t c = mdc_crc(d, 4);
	d[4] = (uint8_t)c; d[5] = (uint8_t)(c >> 8); d[6] = 0;
	uint8_t sr = 0;
	for (int i = 0; i < 7; i++) {
		uint8_t par = 0;
		for (int j = 0; j < 8; j++) {
			sr = (uint8_t)((sr << 1) | ((d[i] >> j) & 1));
			par |= (uint8_t)(((sr ^ (sr >> 2) ^ (sr >> 5) ^ (sr >> 6)) & 1) << j);
		}
		d[7 + i] = par;
	}
}
static int il_pos(int n) { return (16 * n) % 112 + (16 * n) / 112; }	// bit n (low bit first) goes to air bit il_pos(n)
int mdc_tones(uint8_t op, uint8_t arg, uint16_t unit, uint8_t tones[26])
{
	uint8_t d[14], fr[26];
	mdc_data(op, arg, unit, d);
	memset(fr, 0, sizeof fr);
	for (int i = 0; i < 7; i++) fr[i] = 0x55;
	for (int i = 0; i < 5; i++) fr[7 + i] = mdc_sync[i];
	for (int n = 0; n < 112; n++) if ((d[n >> 3] >> (n & 7)) & 1) { int k = il_pos(n); fr[12 + (k >> 3)] |= (uint8_t)(0x80 >> (k & 7)); }
	memset(tones, 0, 26);
	int last = 1;
	for (int n = 0; n < 208; n++) {
		int bit = (fr[n >> 3] >> (7 - (n & 7))) & 1;
		if (bit == last) tones[n >> 3] |= (uint8_t)(1 << (n & 7));
		last = bit;
	}
	return 208;
}

// The receiver: mark and space energy over one bit's samples (sliding, I/Q against two tones), the mark share summed
// over each bit. Differential: a mark bit repeats the last bit, a space flips it. The sync (or its complement) in the
// decoded stream starts a frame.
// EA7JRS 2.1.46: three bit clocks a third of a bit apart, each with its own decoder. The preamble (0x55) is one steady
// tone: there is nothing to lock a clock on before the sync word, so one clock alone, wherever it happened to be, read
// the sync wrong for some arrival times and the burst was lost with no noise at all (none to 31 % of clean bursts by
// the arrival time, 6 % over all). Now the clocks run free until a sync is found (one of the three is always within a
// sixth of a bit) and only then follow the tone changes; when its frame ends a clock goes back to its own third. A
// burst that two of them read is reported once (tests/mdc_test.c).
#define MDC_STEP ((int32_t)((1200LL << 24) / 8000))		// the bit clock: 2^24 a bit, this much a sample
#define MDC_THIRD ((1 << 24) / 3)
static int32_t mi[7], mq[7], si[7], sq[7];		// the last 7 samples' products (one bit is 6.67 samples)
static int32_t smi, smq, ssi, ssq;
static int m_k, m_ph;					// oscillator phase (samples)
static int32_t m_prev_d;
typedef struct { int32_t clock, acc; uint64_t shift; uint8_t last, collect, inv, nb, bits[14]; } mdc_rx_t;
static mdc_rx_t m_rx[3] = { { 0, 0, 0, 1, 0, 0, 0, { 0 } }, { MDC_THIRD, 0, 0, 1, 0, 0, 0, { 0 } }, { 2 * MDC_THIRD, 0, 0, 1, 0, 0, 0, { 0 } } };
static int32_t m_free;					// the clock nothing moves: where each of the three belongs
static uint32_t m_now, m_seen_at, m_seen = 0xFFFFFFFFu;	// samples taken; the last burst reported and when
static const int16_t c12[20] = { 32767, 19260, -10126, -31163, -26509, 0, 26509, 31163, 10126, -19260, -32767, -19260, 10126, 31163, 26509, 0, -26509, -31163, -10126, 19260 };	// 1200 Hz: 20 samples = 3 cycles
static const int16_t s12[20] = { 0, 26509, 31163, 10126, -19260, -32767, -19260, 10126, 31163, 26509, 0, -26509, -31163, -10126, 19260, 32767, 19260, -10126, -31163, -26509 };
static const int16_t c18[40] = { 32767, 5126, -31163, -14876, 26509, 23170, -19260, -29196, 10126, 32364, 0, -32364, -10126, 29196, 19260, -23170, -26509, 14876, 31163, -5126, -32767, -5126, 31163, 14876, -26509, -23170, 19260, 29196, -10126, -32364, 0, 32364, 10126, -29196, -19260, 23170, 26509, -14876, -31163, 5126 };	// 1800 Hz: 40 samples = 9 cycles
static const int16_t s18[40] = { 0, 32364, 10126, -29196, -19260, 23170, 26509, -14876, -31163, 5126, 32767, 5126, -31163, -14876, 26509, 23170, -19260, -29196, 10126, 32364, 0, -32364, -10126, 29196, 19260, -23170, -26509, 14876, 31163, -5126, -32767, -5126, 31163, 14876, -26509, -23170, 19260, 29196, -10126, -32364 };

static void mdc_bit(mdc_rx_t *m, int tone_mark)
{
	int bit = tone_mark ? m->last : !m->last;
	m->last = (uint8_t)bit;
	if (m->collect) {
		int b = bit ^ m->inv;
		if (b) m->bits[m->nb >> 3] |= (uint8_t)(0x80 >> (m->nb & 7));
		if (++m->nb == 112) {
			m->collect = 0;
			m->clock = (int32_t)((uint32_t)(m_free + (int32_t)(m - m_rx) * MDC_THIRD) & 0xFFFFFFu);	// back to its own third
			uint8_t d[14] = { 0 };
			for (int n = 0; n < 112; n++) { int k = il_pos(n); if ((m->bits[k >> 3] >> (7 - (k & 7))) & 1) d[n >> 3] |= (uint8_t)(1 << (n & 7)); }
			uint16_t c = mdc_crc(d, 4);
			int good = d[4] == (uint8_t)c && d[5] == (uint8_t)(c >> 8);
			// one bit wrong in the six data bytes: the flip that makes the CRC and nearly all of the parity agree
			for (int f = 0; f < 48 && !good; f++) {
				uint8_t e[14];
				memcpy(e, d, 14);
				e[f >> 3] ^= (uint8_t)(1 << (f & 7));
				uint16_t ce = mdc_crc(e, 4);
				if (e[4] != (uint8_t)ce || e[5] != (uint8_t)(ce >> 8)) continue;
				uint8_t chk[14];
				mdc_data(e[0], e[1], (uint16_t)(e[2] << 8 | e[3]), chk);
				int bad = 0;
				for (int i = 7; i < 14; i++) for (uint8_t x = (uint8_t)(chk[i] ^ e[i]); x; x &= (uint8_t)(x - 1)) bad++;
				if (bad <= 4) { memcpy(d, e, 14); good = 1; }
			}
			uint32_t id = (uint32_t)d[0] << 24 | (uint32_t)d[1] << 16 | (uint32_t)d[2] << 8 | d[3];
			if (good && !(id == m_seen && m_now - m_seen_at < 1600u)) {	// (not the burst the clock beside this one has just given: 200 ms)
				m_seen = id; m_seen_at = m_now;
				an_heard.mdc_op = d[0]; an_heard.mdc_arg = d[1]; an_heard.mdc_unit = (uint16_t)(d[2] << 8 | d[3]);
				an_heard.mdc_count++; an_heard.seq++;
			}
		}
		return;
	}
	m->shift = (m->shift << 1) | (uint64_t)bit;
	uint64_t w = m->shift & 0xFFFFFFFFFFull, s = 0x07092A446Full;
	int e0 = 0, e1 = 0;
	for (uint64_t x = w ^ s; x; x &= x - 1) e0++;
	for (uint64_t x = w ^ (s ^ 0xFFFFFFFFFFull); x; x &= x - 1) e1++;
	if (e0 <= 3 || e1 <= 3) { m->collect = 1; m->inv = e1 <= 3; m->nb = 0; memset(m->bits, 0, sizeof m->bits); }
}

static void mdc_sample(int32_t x)		// x: the sample whole (16 bits)
{
	int k12 = m_k % 20, k18 = m_k % 40;
	m_k = (m_k + 1) % 40;
	int j = m_ph % 7;
	int32_t a = (x * c12[k12]) >> 15, b = (x * s12[k12]) >> 15, c = (x * c18[k18]) >> 15, d = (x * s18[k18]) >> 15;
	smi += a - mi[j]; smq += b - mq[j]; ssi += c - si[j]; ssq += d - sq[j];
	mi[j] = a; mq[j] = b; si[j] = c; sq[j] = d;
	m_ph++; m_now++;
	int64_t pm = (int64_t)smi * smi + (int64_t)smq * smq, ps = (int64_t)ssi * ssi + (int64_t)ssq * ssq;
	// the mark share, -256 (space) .. 256 (mark); a tone change flips the state past +-64 (hysteresis)
	int32_t r = pm + ps > 0 ? (int32_t)((pm - ps) * 256 / (pm + ps)) : 0;
	int change = 0;
	if ((m_prev_d >= 0 && r < -64) || (m_prev_d < 0 && r > 64)) { m_prev_d = r < 0 ? -1 : 1; change = 1; }
	m_free = (int32_t)((uint32_t)(m_free + MDC_STEP) & 0xFFFFFFu);
	for (int i = 0; i < 3; i++) {
		mdc_rx_t *m = &m_rx[i];
		m->acc += r;
		// a change (late by half a bit in the energy window) belongs at the clock's middle, so the clock's wrap falls
		// at the middle of the (late) bit: followed only inside a frame (before the sync the three stay apart)
		if (change && m->collect) m->clock -= (m->clock - (1 << 23)) / 6;
		m->clock += MDC_STEP;
		if (m->clock >= (1 << 24)) {
			m->clock -= 1 << 24;
			mdc_bit(m, m->acc > 0);		// the bit's tone by the share summed over the bit
			m->acc = 0;
		}
	}
}

// ---- Morse ----
// 6 Goertzel bins (500..1000 Hz, 10 ms blocks): tonality against both total block energy and out-of-tone bins rejects
// broadband noise, QRN clicks and out-of-band tones immediately; dual-threshold hysteresis + 20 ms debounce prevents
// edge chatter; Q3 dot tracker (1/8 block) adapts cleanly across 5..40 WPM and QSB fading.
#define CW_MIN_POW 150000LL	// absolute floor (rejects digital silence and low idle hum)
#define CW_MIN_FLR 20000LL
static gz_t cw_g[6];
static int64_t cw_e;		// block energy over 80 samples (10 ms)
static int cw_len, cw_off;
static uint8_t cw_n, cw_on, cw_pend, cw_spaced, cw_ns;	// (EA7JRS: bytes: the RAM left for the stack is counted, tools/stack_depth.sh)
static int16_t cw_dot_x8 = 48;	// dot length in 1/8 of a 10 ms block (48 = 60 ms = 20 WPM)
static int64_t cw_floor = CW_MIN_FLR, cw_peak = CW_MIN_POW;
static char cw_sym[8];
static const char *const morse = "ETIANMSURWDKGOHVF?L?PJBXCYZQ??54?3???2??+????16=/?????7???8?90";	// tree order
// EA7JRS: NAV (VOR / ILS) ident: a 1020 +-50 Hz tone (ICAO Annex 10) keying the same 2-4 letters over and over, slowly.
// So in NAV the bins sit 25 Hz apart round 1020 Hz and add up 20 ms instead of 10 (the tone stands out twice as much from
// the noise), the speed starts at 10 WPM (right from the first letter between 5 and 14) and the ident is taken as
// confirmed when the same word is in the text again. The text itself is the memory: no RAM of its own
static uint8_t cw_nav;
static uint16_t nav_age;	// 20 ms blocks since the confirmed ident was last heard
#define NAV_DOT 100		// 9.6 WPM
#define NAV_HI 9		// the tone's share of the sound: over this it is on, under NAV_LO off
#define NAV_LO 6
#define NAV_KEEP 3000		// 60 s without it: not confirmed any more (a station off the air for work sends no ident)
static void nav_word(void)	// a word has ended: is it in the text from before?
{
	const char *t = an_heard.cw; int n = (int)strlen(t), l = 0, seen = 0, real = 0;
	while (l < n && t[n - 1 - l] != ' ') { char c = t[n - 1 - l]; if (c < 'A' || c > 'Z') return; if (c != 'E' && c != 'T') real = 1; l++; }
	if (l < 2 || l > 4 || !real) return;	// (E and T alone are what voice and noise make)
	const char *w = t + n - l;
	for (int i = 0; i + l < n - l; i++)
		if ((i == 0 || t[i - 1] == ' ') && t[i + l] == ' ' && !memcmp(t + i, w, (size_t)l)) seen++;
	if (seen < (l == 2 ? 2 : 1)) return;	// two letters come out of noise more easily: three times
	memcpy(an_heard.cw_ident, w, (size_t)l); an_heard.cw_ident[l] = 0;
	nav_age = 0; an_heard.seq++;
}
// EA7JRS: the speed from the marks themselves. A mark was a dot if no longer than twice the dot learned so far; at a
// speed well under that one every dot was a dash, the "dash" taught a third of itself, and it stayed there: T TT TTT
// instead of the text and three times the WPM on the screen (5 read 15, 9 read 27; 11 read 33 after a faster station).
// The other way round, a much faster one was all dots. Now the last marks are looked at together: two lengths, the short
// ones are the dots; all alike, the shortest space (one dot) says which they are. Only a dot that is clearly wrong is
// replaced, so the tracker does the rest as before
#define CW_NM 6
static uint8_t cw_mk[CW_NM], cw_sp[CW_NM], cw_nm, cw_before, cw_bad;	// the last marks and the space before each (10 ms)
static void cw_speed(int mark, int gap)		// gap: the space before this mark
{
	if (mark > 250) return;
	if (gap > 250) gap = 250;
	if (cw_nm == CW_NM) { memmove(cw_mk, cw_mk + 1, CW_NM - 1); memmove(cw_sp, cw_sp + 1, CW_NM - 1); cw_nm--; }
	cw_sp[cw_nm] = (uint8_t)gap; cw_mk[cw_nm++] = (uint8_t)mark;
	if (cw_nm < 4) return;
	int lo = 255, hi = 0, sum = 0, n = 0, sp = 255, dot;
	for (int i = 0; i < cw_nm; i++) {
		if (i && cw_sp[i] < sp) sp = cw_sp[i];		// (the first one: from before the window)
		if (cw_mk[i] < lo) lo = cw_mk[i];
		if (cw_mk[i] > hi) hi = cw_mk[i];
	}
	int two = hi * 5 >= lo * 11;			// 2.2 times: dots and dashes
	for (int i = 0; i < cw_nm; i++) if (!two || cw_mk[i] * 2 < lo + hi) { sum += cw_mk[i]; n++; }
	dot = sum * 8 / n;
	if (!two && lo >= sp * 2) dot /= 3;		// all dashes
	if (dot <= cw_dot_x8 * 2 && dot * 2 >= cw_dot_x8) cw_bad = 0;
	else if (++cw_bad >= 3) { cw_bad = 0; cw_dot_x8 = (int16_t)dot; }		// twice off, three marks running (an uneven hand is not)
}
static void cw_reset(void)
{
	cw_nm = cw_bad = 0;
	cw_on = cw_len = cw_off = cw_pend = cw_spaced = cw_ns = 0;
	cw_dot_x8 = cw_nav ? NAV_DOT : 48;
	cw_floor = CW_MIN_FLR;
	cw_peak = CW_MIN_POW;
	for (int i = 0; i < 6; i++) cw_g[i].s1 = cw_g[i].s2 = 0;
	cw_n = 0; cw_e = 0;
}
static void cw_letter(void)
{
	if (!cw_ns) return;
	int idx = 1;
	for (int i = 0; i < cw_ns; i++) idx = idx * 2 + (cw_sym[i] == '-');
	char ch = idx - 2 < 62 && idx >= 2 ? morse[idx - 2] : '?';
	cw_ns = 0;
	int n = (int)strlen(an_heard.cw);
	if (n >= (int)sizeof an_heard.cw - 1) { memmove(an_heard.cw, an_heard.cw + 1, (size_t)n); n--; }
	an_heard.cw[n] = ch; an_heard.cw[n + 1] = 0;
	an_heard.seq++;
}
static void cw_space(void)
{
	int n = (int)strlen(an_heard.cw);
	if (!n || an_heard.cw[n - 1] == ' ') return;
	if (cw_nav) nav_word();
	if (n >= (int)sizeof an_heard.cw - 1) { memmove(an_heard.cw, an_heard.cw + 1, (size_t)n); n--; }
	an_heard.cw[n] = ' '; an_heard.cw[n + 1] = 0;
}
static void cw_block(void)	// every 80 samples (10 ms); in NAV every 160 (20 ms)
{
	int64_t p[6], best = 0;
	int bi = 0, st = cw_nav ? 2 : 1;	// st: this block's length in 10 ms
	for (int i = 0; i < 6; i++) {
		p[i] = gz_pow(&cw_g[i]);
		if (p[i] > best) { best = p[i]; bi = i; }
	}
	int64_t e = cw_e; cw_e = 0;
	// Sum peak bin with its strongest neighbor (handles tones midway between 100 Hz bins, e.g. 650 Hz)
	int64_t nb = 0;
	if (bi > 0 && p[bi - 1] > nb) nb = p[bi - 1];
	if (bi < 5 && p[bi + 1] > nb) nb = p[bi + 1];
	int64_t sig = best + nb;
	// Out-of-tone background from bins >= 200 Hz away from peak
	int64_t bg_sum = 0; int bg_cnt = bi < 5;
	for (int i = 0; i < 6; i++) if (i < bi - 1 || i > bi + 1) { bg_sum += p[i]; bg_cnt++; }
	int64_t bg = bg_cnt ? bg_sum / bg_cnt : 0;
	// Pure in-band tone gives sig ~ 32..40 * e; broadband noise gives ~ 2..4 * e; out-of-band tone gives < 1 * e
	int tonal_hi = sig > e * 10 && best > bg * 6;
	int tonal_lo = sig <= e * 5 || best <= bg * 2;
	if (cw_nav) {	// (EA7JRS: over 20 ms the tone gives up to 80 * e, and the noise what it gave)
		tonal_hi = sig > e * NAV_HI; tonal_lo = sig <= e * NAV_LO;
		if (nav_age < NAV_KEEP) nav_age++;
		else if (an_heard.cw_ident[0]) { an_heard.cw_ident[0] = 0; an_heard.seq++; }
	}
	if (tonal_hi && sig > cw_peak) cw_peak = sig;
	else if (cw_peak > CW_MIN_POW) cw_peak -= cw_peak / 48;
	if (sig < cw_floor) {
		cw_floor -= (cw_floor - sig) / 16 + 1;
		if (cw_floor < CW_MIN_FLR) cw_floor = CW_MIN_FLR;
	} else if (!cw_on || cw_len > 100) {
		cw_floor += (sig - cw_floor) / 128 + 1;
	}
	int hi = tonal_hi && sig > CW_MIN_POW && sig > cw_floor * 3 && sig * 48 > cw_peak;
	int lo = tonal_lo || sig <= (CW_MIN_POW / 2) || sig <= cw_floor * 2 || sig * 96 <= cw_peak;
	int raw_on = cw_on ? !lo : hi;
	if (raw_on != cw_on) {
		if (++cw_pend >= 2) {			// symmetric 20 ms debounce: drops 10 ms clicks and dropouts
			cw_pend = 0;
			if (raw_on) {
				int gap = cw_off > st ? cw_off - st : 0;
				cw_before = (uint8_t)(gap > 250 ? 250 : gap);
				if (cw_ns && gap * 32 >= 9 * cw_dot_x8) cw_letter();			// >= 2.25 dots
				if (!cw_spaced && gap * 8 >= 5 * cw_dot_x8) { cw_space(); cw_spaced = 1; }	// >= 5.0 dots
				cw_on = 1; cw_len = 2 * st; cw_off = 0; cw_spaced = 0;
			} else {
				int mark = cw_len > st ? cw_len - st : 0;
				if (mark >= 2) {
					if (!cw_nav) cw_speed(mark, cw_before);
					if (mark * 8 <= 2 * cw_dot_x8) {
						if (cw_ns < 7) cw_sym[cw_ns++] = '.';
						cw_dot_x8 = (cw_dot_x8 * 3 + mark * 8) / 4;
					} else if (mark * 8 <= 8 * cw_dot_x8) {
						if (cw_ns < 7) cw_sym[cw_ns++] = '-';
						if (mark * 8 <= 6 * cw_dot_x8)
							cw_dot_x8 = (cw_dot_x8 * 3 + (mark * 8 + 1) / 3) / 4;
					} else {
						cw_ns = 0;		// long steady carrier: not a Morse character
					}
					if (cw_dot_x8 < 24) cw_dot_x8 = 24;	// max ~40 WPM (30 ms dot)
					if (cw_dot_x8 > 192) cw_dot_x8 = 192;	// min ~5 WPM (240 ms dot)
					if (cw_nav && cw_dot_x8 < 56) cw_dot_x8 = 56;	// EA7JRS: no ident is faster than ~17 WPM
					an_heard.cw_wpm = (uint16_t)((960 + cw_dot_x8 / 2) / cw_dot_x8);	// (rounded: 11 read 10)
				}
				cw_on = 0; cw_len = 0; cw_off = 2 * st;
			}
			return;
		}
	} else cw_pend = 0;
	if (cw_on) {
		cw_len += st;
	} else {
		cw_off += st;
		if (cw_ns && cw_off * 8 >= 3 * cw_dot_x8) cw_letter();				// >= 3.0 dots
		if (!cw_spaced && cw_off * 8 >= 6 * cw_dot_x8) { cw_space(); cw_spaced = 1; }	// >= 6.0 dots
	}
}

// ---- the 1050 Hz weather alert tone (1.1): how long it has been there without a break (ms) ----
static gz_t wa_g; static int wa_n; static int64_t wa_e; volatile uint32_t an_1050_ms;
static void wa_block(void)
{
	int64_t p = gz_pow(&wa_g);
	if (wa_e > 160LL * 200 * 200 && p * 4 > wa_e * 160) an_1050_ms += 20; else an_1050_ms = 0;	// a strong tone, mostly 1050 Hz
	wa_e = 0;
}

// ---- EA7JRS: 121.5 MHz distress beacon: the ELT / EPIRB / PLB swept AM audio tone ----
// ICAO Annex 10 / ITU-R M.690: an AM tone that sweeps DOWNWARD across roughly 300-1600 Hz, 2-4 sweeps per second (a
// measured real recording: ~2.4 sweeps/s). Narrow Goertzel bins miss a wide sweep, and the absolute high/low band of
// an off-air beacon drifts (its harmonics keep the detected tone above the low end), so the detector is band-agnostic:
// each 20 ms block estimates the dominant audio frequency by the zero-crossing rate of the DC-blocked audio after a
// one-pole low-pass near 2 kHz (the low-pass kills the HF hiss that would over-count crossings). Over a 2.5 s window
// we look at that frequency track and count how many times it crosses its own mean going downward (one per sweep) and
// how far it swings (max - min), and the shape of the sweep: it slides down little by little and jumps back at once. Of its
// steps from one block to the next about 9 in 10 go down a little; in speech, Morse, 5-tone calls or packet about half do
// (real recordings of each: they used to set it off); with noise on top fewer do, and then the track has to repeat itself
// at a steady rhythm. All of it for a second. A distress beacon gives ~2-4 downward crossings per second over a wide swing; a steady
// CW note or DTMF pair barely swings and is rejected, voice is not loud enough often enough, and an over-fast siren
// crosses too many times. an_heard.elt is a 0..100 confidence, latched ~2 s past the last hit so the screen and alarm
// do not flicker.
static int elt_n, elt_dc, elt_lp, elt_prev, elt_zc, elt_pk;	// per-sample: DC, 2 kHz low-pass, last sign; per-block: crossings, peak
#define ELT_WIN 125				// 125 blocks of 20 ms = 2.5 s
static uint8_t elt_ring[ELT_WIN];		// per block: the dominant frequency in 16 Hz steps (1..254), 0 = quiet
static int elt_head, elt_fill, elt_hold, elt_run;
static void elt_block(void);
static void elt_reset(void) { elt_n = elt_dc = elt_lp = elt_prev = elt_zc = elt_pk = 0; elt_head = elt_fill = elt_hold = elt_run = 0; }
static inline void elt_sample(int32_t v)	// one 8 kHz sample: DC-block, low-pass to 2 kHz, count zero crossings and the peak
{
	elt_dc += (v - elt_dc) >> 6;			// slow running mean (~8 ms) removes any DC offset
	int32_t a = v - elt_dc;
	elt_lp += ((a - elt_lp) * 203) >> 8;		// one-pole low-pass, cutoff ~2 kHz (drops the HF hiss)
	int32_t s = elt_lp >= 0 ? 1 : -1, m = elt_lp < 0 ? -elt_lp : elt_lp;
	if (s != elt_prev && elt_prev) elt_zc++;
	elt_prev = (int)s;
	if (m > elt_pk) elt_pk = (int)m;
	if (++elt_n == 160) { elt_block(); elt_n = elt_zc = elt_pk = 0; }
}
static int elt_rhythm(int mean)			// how well the track repeats itself 1.8 to 5 times a second: the best correlation, %
{
	int top = 0;
	for (int lag = 10; lag <= 28; lag++) {
		int xy = 0, xx = 1, yy = 1;
		for (int i = lag; i < ELT_WIN; i++) {
			int a = elt_ring[(elt_head + i) % ELT_WIN], b = elt_ring[(elt_head + i - lag) % ELT_WIN];
			if (!a || !b) continue;
			a -= mean; b -= mean; xy += a * b; xx += a * a; yy += b * b;
		}
		int den = (xx >> 1) + (yy >> 1) + 1, r = xy > 0 ? (int)((int64_t)xy * 100 / den) : 0;
		if (r > top) top = r;
	}
	return top;
}
static void elt_block(void)
{
	int f = elt_zc * 8000 / (2 * 160);		// dominant audio frequency this 20 ms block, Hz
	int code = elt_pk > 300 ? f / 16 : 0;		// quantise to 16 Hz steps, 0 when too quiet to count
	if (code > 254) code = 254; else if (code == 0 && elt_pk > 300) code = 1;
	if (elt_fill < ELT_WIN) elt_fill++;
	elt_ring[elt_head] = (uint8_t)code; elt_head = (elt_head + 1) % ELT_WIN;
	int tone = 0, sum = 0, lo = 255, hi = 0;
	for (int i = 0; i < elt_fill; i++) {
		int v = elt_ring[(elt_head + ELT_WIN - elt_fill + i) % ELT_WIN];
		if (v) { tone++; sum += v; if (v < lo) lo = v; if (v > hi) hi = v; }
	}
	int down = 0;
	if (tone) {
		int mean = sum / tone, above = -1;
		for (int i = 0; i < elt_fill; i++) {		// count downward crossings of the frequency's own mean
			int v = elt_ring[(elt_head + ELT_WIN - elt_fill + i) % ELT_WIN];
			if (!v) continue;
			int a = v >= mean;
			if (above == 1 && !a) down++;
			above = a;
		}
	}
	int slide = 0, steps = 0;
	for (int i = 1; i < elt_fill; i++) {
		int v0 = elt_ring[(elt_head + ELT_WIN - elt_fill + i - 1) % ELT_WIN], v1 = elt_ring[(elt_head + ELT_WIN - elt_fill + i) % ELT_WIN];
		if (v0 && v1) { steps++; if (v1 < v0 && v0 - v1 <= 24) slide++; }
	}
	int ok = elt_fill >= ELT_WIN && tone * 10 >= elt_fill * 6	// a loud tone present >= 60 % of the window
		 && (hi - lo) * 16 >= 400				// the frequency swings at least ~400 Hz (not a steady note)
		 && down >= 4 && down <= 16				// ~1.6 .. 6.4 downward sweeps per second
		 && (slide * 100 >= steps * 70 || (slide * 100 >= steps * 50 && elt_rhythm(sum / tone) >= 60));
	elt_run = ok ? elt_run + 1 : 0;
	if (elt_run >= 50) {						// for a whole second: speech gets there for a moment now and then
		if (!elt_hold) { an_heard.elt_count++; an_heard.seq++; }
		an_heard.elt = (uint8_t)(down >= 6 && (hi - lo) * 16 >= 700 ? 100 : 70);
		elt_hold = 100;						// keep it latched ~2 s past the last hit
	} else if (elt_hold > 0 && --elt_hold == 0) { an_heard.elt = 0; an_heard.seq++; }
}
static uint16_t cw_center = 700;	// EA7JRS: the CW decoder's centre tone (follows Settings > CW pitch)
static void cw_bins(void)	// EA7JRS: the 6 bins: 100 Hz apart, pitch-200..pitch+300; in NAV round 1020 Hz (every one has to be in coef's table)
{
	static const int16_t off[6] = { -200, -100, 0, 100, 200, 300 }, nav[6] = { 970, 995, 1020, 1045, 1070, 1300 };
	for (int i = 0; i < 6; i++) { int f = cw_nav ? nav[i] : cw_center + off[i]; if (f < 200) f = 200; else if (f > 1300) f = 1300; cw_g[i].c = coef((uint16_t)f); }
}
void an_cw_pitch(int hz)		// EA7JRS: centre the CW decoder on the pitch
{
	if (hz < 300) hz = 300; else if (hz > 1000) hz = 1000;
	cw_center = (uint16_t)hz;
	if (dt_ready) cw_bins();	// (else an_samples sets them the first time it runs)
}
void an_cw_nav(int on)		// EA7JRS: NAV ident on / off; on again for each frequency, so one beacon's ident never stays for the next
{
	cw_nav = on != 0;
	an_heard.cw[0] = 0; an_heard.cw_ident[0] = 0; an_heard.seq++;
	cw_reset();
	if (dt_ready) cw_bins();
}
void an_samples(const int16_t *x, int n)
{
	if (!dt_ready) {
		for (int i = 0; i < 8; i++) dt[i].c = coef(dt_f[i]);
		wa_g.c = coef(1050);
		dt_ready = 1;
		cw_bins();
	}
	for (int i = 0; i < n; i++) {
		int32_t v = x[i] >> 2;
		for (int k = 0; k < 8; k++) gz_step(&dt[k], v);
		dt_e += (int64_t)v * v;
		if (++dt_n == 205) { dtmf_block(); dt_n = 0; dt_e = 0; }
		mdc_sample(x[i]);	// EA7JRS 2.1.46: whole, not a quarter: a burst recorded low was lost in the rounding
		for (int k = 0; k < 6; k++) gz_step(&cw_g[k], v);
		cw_e += (int64_t)v * v;
		if (++cw_n >= (cw_nav ? 160 : 80)) { cw_block(); cw_n = 0; }
		gz_step(&wa_g, v); wa_e += (int64_t)v * v;
		if (++wa_n == 160) { wa_block(); wa_n = 0; }
		elt_sample(v);		// EA7JRS: 121.5 MHz distress swept-tone detector
	}
}

// ---- VOX ----
// 1.5: the microphone's level from channel 1 of the SoC's ADC, as the factory program's VOX
// reads it (board.c adc_poll; radio.c reads it every 10 ms while VOX is on). Until 1.4.1 VOX listened for the mic's
// PCM from the HR_C7000's codec, which on a test radio never keyed: in FM that PCM doesn't carry the mic
static volatile int vox_mic = -1;		// the last reading (0..1023), -1 none yet
static volatile uint32_t vox_reads;
void vox_level_in(int v) { vox_mic = v; vox_reads++; }
// the meter under Settings > FM > VOX: the last reading, or -1 when none came for 300 ms (VOX is off)
int vox_meter(void)
{
	static uint32_t seen, at;
	uint32_t now = board_ticks();
	if (vox_reads != seen) { seen = vox_reads; at = now; return vox_mic; }
	return now - at < 300u * TICK_MS ? vox_mic : -1;
}
// a level's threshold: the factory's for its levels 1, 2, 3, 5 and 8 (114, 134, 152, 159, 162, 165, 168, 171, 174)
int vox_thr(int level) { static const int16_t t[6] = { 0, 114, 134, 152, 162, 171 }; return t[level < 0 || level > 5 ? 0 : level]; }
// 1 while speech is on, with a hang time: keyed after 20 ms over the level's threshold (the factory: two readings in
// a row), let go after 1.2 s under it; while VOX transmits the threshold is 6 lower, so a voice that drops a little
// doesn't end the transmission. A reading older than 100 ms counts as quiet
int vox_keyed(int level, uint32_t ms, int tx)
{
	static int keyed; static uint32_t over_ms, under_ms, seen, stale_ms;
	if (!level) { keyed = 0; over_ms = under_ms = 0; return 0; }
	if (vox_reads != seen) { seen = vox_reads; stale_ms = 0; } else stale_ms += ms;
	int loud = stale_ms < 100 && vox_mic > vox_thr(level) - (tx ? 6 : 0);
	if (loud) { over_ms += ms; under_ms = 0; } else { under_ms += ms; over_ms = 0; }
	if (!keyed && over_ms >= 20) keyed = 1;
	if (keyed && under_ms >= 1200) keyed = 0;			// the hang time
	return keyed;
}
