// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The 121.5 MHz distress-beacon swept-tone detector (analog.c, an_heard.elt). The real off-air recording it was tuned
// against (Wikimedia "Radio beacon of distress on 121,5 MHz") decodes with confidence 100; here it runs against
// synthesized signals so the check needs no sound file. The ICAO Annex 10 / ITU-R M.690 tone sweeps DOWNWARD across
// ~300-1600 Hz, 2-4 sweeps per second; a steady note, noise and an over-fast siren must be rejected.
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include "../src/analog.h"

// analog.c calls these two; stub them for the host test
uint32_t board_ticks(void) { return 0; }
int il_pos(void) { return 0; }

static int16_t buf[800];
static double ph;
static void sweep(double sec, double fhi, double flo, double rate, double amp)
{
	int tot = (int)(sec * 8000); double sp = 1.0 / rate; static double t;
	for (int done = 0; done < tot;) {
		int m = tot - done > 800 ? 800 : tot - done;
		for (int i = 0; i < m; i++) { double fr = fmod(t, sp) / sp; double f = fhi - (fhi - flo) * fr; ph += 2 * M_PI * f / 8000.0; buf[i] = (int16_t)(amp * 32000 * sin(ph)); t += 1.0 / 8000.0; }
		an_samples(buf, m); done += m;
	}
}
static void steady(double sec, double f, double amp)
{
	int tot = (int)(sec * 8000);
	for (int done = 0; done < tot;) {
		int m = tot - done > 800 ? 800 : tot - done;
		for (int i = 0; i < m; i++) { ph += 2 * M_PI * f / 8000.0; buf[i] = (int16_t)(amp * 32000 * sin(ph)); }
		an_samples(buf, m); done += m;
	}
}
static unsigned rs = 12345;
static int rnd(void) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16) & 0x7fff) - 16384; }
static void noise(double sec, double amp)
{
	int tot = (int)(sec * 8000);
	for (int done = 0; done < tot;) {
		int m = tot - done > 800 ? 800 : tot - done;
		for (int i = 0; i < m; i++) { buf[i] = (int16_t)(amp * rnd()); }
		an_samples(buf, m); done += m;
	}
}

int main(void)
{
	int fails = 0;
#define CK(name, cond) do { if (cond) printf("ok   %s\n", name); else { printf("FAIL %s\n", name); fails++; } } while (0)

	// 1. The 121.5 swept distress tone (measured params: ~2.4/s, 1600->500 Hz) must fire
	an_clear(); sweep(4.5, 1600, 500, 2.4, 0.9);
	CK("swept distress tone detected", an_heard.elt > 0 && an_heard.elt_count > 0);

	// 2. A steady 700 Hz note (like CW) must NOT fire
	an_clear(); steady(3.5, 700, 0.9);
	CK("steady 700 Hz low note ignored", an_heard.elt == 0);

	// 3. A steady 1477 Hz note must NOT fire
	an_clear(); steady(3.5, 1477, 0.9);
	CK("steady 1477 Hz high note ignored", an_heard.elt == 0);

	// 4. Noise must NOT fire
	an_clear(); noise(3.5, 0.5);
	CK("noise ignored", an_heard.elt == 0);

	// 5. A faster siren-like sweep at 10/s (not an ELT) must NOT fire (too many crossings)
	an_clear(); sweep(3.5, 1600, 500, 10.0, 0.9);
	CK("over-fast 10/s sweep rejected", an_heard.elt == 0);

	// 5b. Speech-like: the pitch wanders up and down at no fixed rhythm, with pauses (real speech, Morse, 5-tone calls and
	// packet set off the detector until it looked at the shape of the sweep)
	an_clear(); { double f = 800; for (int k = 0; k < 400; k++) { f += (rnd() % 400); if (f < 300) f = 300; if (f > 1700) f = 1700; if ((rs >> 20) % 7 == 0) steady(0.06, 0, 0); else steady(0.06, f, 0.9); } }
	CK("a wandering pitch (speech) ignored", an_heard.elt_count == 0);
	// 5c. 5-tone calls, one after another
	an_clear(); { static const int t5[5] = { 1860, 1124, 1540, 1640, 1197 }; for (int k = 0; k < 20; k++) { for (int i = 0; i < 5; i++) steady(0.1, t5[i], 0.9); steady(0.2, 0, 0); } }
	CK("5-tone calls ignored", an_heard.elt_count == 0);

	// 6. The latch sets during the tone and releases within a few seconds of quiet
	an_clear(); sweep(4.5, 1600, 500, 2.4, 0.9); int was = an_heard.elt; steady(4.0, 0, 0.0);
	CK("latch set during the tone", was > 0);
	CK("latch releases after the tone stops", an_heard.elt == 0);

	printf(fails ? "\nelt_test: %d FAILED\n" : "\nelt_test: all passed\n", fails);
	return fails ? 1 : 0;
}
