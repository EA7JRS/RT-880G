// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the SINAD meter on the PC (make test): a 1 kHz tone with white noise of known power (plain SINAD
// expected 10·log10((A²/2 + s²)/s²)), the psophometric figure against the O.41 table computed here by FFT, and the
// integer log.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../src/sinad.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static double gauss(void) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
// the O.41 table (dB from 800 Hz), log-frequency interpolation; white noise's weighted power = mean of the gains
static const double tf[] = { 16.66, 50, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1200, 1400, 1600, 1800, 2000, 2500, 3000, 3500, 4000 };
static const double tg[] = { -85, -63, -41, -21, -10.6, -6.3, -3.6, -2.0, -0.9, 0, 0.6, 1.0, 0, -0.9, -1.7, -2.4, -3.0, -4.2, -5.6, -8.5, -15 };
static double o41(double f)
{
	if (f <= tf[0]) return -85;
	if (f >= 4000) return -15;
	for (int i = 1; i < 21; i++) if (f <= tf[i]) { double t = (log(f) - log(tf[i - 1])) / (log(tf[i]) - log(tf[i - 1])); return tg[i - 1] + t * (tg[i] - tg[i - 1]); }
	return -15;
}

int main(void)
{
	srand(7);
	CHECK(sinad_db10(100, 1) == 200, "log 100: %d", (int)sinad_db10(100, 1));
	CHECK(sinad_db10(2, 1) == 30, "log 2: %d", (int)sinad_db10(2, 1));
	CHECK(abs(sinad_db10(1000000, 63) - 420) <= 1, "log 15873: %d", (int)sinad_db10(1000000, 63));
	CHECK(sinad_db10(1, 10) == -100, "log 0.1: %d", (int)sinad_db10(1, 10));
	// white noise through O.41: its weighted share of the 0-4 kHz band
	double wsum = 0; for (int k = 1; k <= 4000; k++) wsum += pow(10, o41(k) / 10); wsum /= 4000;
	const double g1k = pow(10, 1.0 / 10);		// the table at 1 kHz
	for (double want = 6; want <= 40; want += 2) {
		double a = 8000, s2 = a * a / 2 / pow(10, want / 10);	// SNR = want dB
		double plain = 10 * log10((a * a / 2 + s2) / s2), psof = 10 * log10((a * a / 2 * g1k + s2 * wsum) / (s2 * wsum));
		sinad_reset();
		sinad_res_t r = { 0 }, last = { 0 };
		int16_t buf[160]; int got = 0;
		for (int t = 0; t < 4 * SINAD_N; t += 160) {	// 4 s: the first second lets the filter settle
			for (int i = 0; i < 160; i++) {
				double v = a * sin(2 * M_PI * 1000.0 * (t + i) / 8000 + 0.3) + sqrt(s2) * gauss() + 200;
				buf[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
			}
			if (sinad_feed(buf, 160, &r)) { got++; last = r; }
		}
		CHECK(got == 4, "seconds: %d", got);
		CHECK(fabs(last.sinad10 / 10.0 - plain) < 0.5, "plain %.1f: got %.1f", plain, last.sinad10 / 10.0);
		CHECK(fabs(last.psof10 / 10.0 - psof) < 0.7, "psof %.1f: got %.1f (plain %.1f)", psof, last.psof10 / 10.0, plain);
		CHECK(last.tone_pct >= 75, "tone share %d", (int)last.tone_pct);
	}
	// no tone: noise only
	{
		sinad_reset(); sinad_res_t r = { 0 }; int16_t b[160];
		for (int t = 0; t < 2 * SINAD_N; t += 160) { for (int i = 0; i < 160; i++) b[i] = (int16_t)(3000 * gauss()); sinad_feed(b, 160, &r); }
		CHECK(r.tone_pct < 5 && r.sinad10 < 5, "noise: share %d sinad %d", (int)r.tone_pct, (int)r.sinad10);
		CHECK(r.rms > 2800 && r.rms < 3200, "rms %d", (int)r.rms);
	}
	printf("sinad_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
