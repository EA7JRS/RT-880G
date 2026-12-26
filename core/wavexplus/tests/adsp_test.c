// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// adsp.c on the PC: the CW band pass (700 Hz in, 1.5 kHz out), the notch (a steady whistle under changing "speech"
// taken away) and the noise reduction (a note in white noise comes out cleaner).
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "../src/adsp.h"
static int fails;
static void check(const char *w, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", w); if (!ok) fails++; }
static unsigned rs = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rs = rs * 1103515245u + 12345u; s += (rs >> 16) / 65536.0; } return s - 6; }
static double tone_gain(double hz)
{
	static int16_t b[160]; double ph = 0, si = 0, so = 0;
	adsp_set(ADSP_CLEAN);
	for (int f = 0; f < 50; f++) {
		for (int i = 0; i < 160; i++) { b[i] = (int16_t)(8000 * sin(ph)); ph += 2 * M_PI * hz / 8000; if (f >= 20) si += (double)b[i] * b[i]; }
		adsp_run(b, 160, 1);
		if (f >= 20) for (int i = 0; i < 160; i++) so += (double)b[i] * b[i];
	}
	return 10 * log10(so / si);
}
static int zin_measure_a(double hz, double amp)	// EA7JRS: feed a hz tone (amplitude amp) through the CW path, read ZIN
{
	int16_t b[160]; double ph = 0;
	adsp_set(ADSP_CLEAN); adsp_cw(3, 0); adsp_reset();	// 250 Hz filter, 700 Hz pitch
	for (int f = 0; f < 16; f++) {				// 2560 samples: the CW filter settles, 3 ZIN windows
		for (int i = 0; i < 160; i++) { b[i] = (int16_t)(amp * sin(ph)); ph += 2 * M_PI * hz / 8000; }
		adsp_run(b, 160, 1);
	}
	return adsp_cw_zin();
}
static int zin_measure(double hz) { return zin_measure_a(hz, 9000); }
int main(void)
{
	double g700 = tone_gain(700), g500 = tone_gain(500), g1k5 = tone_gain(1500), g300 = tone_gain(300);
	printf("     CW band pass: 700 Hz %.1f dB, 500 Hz %.1f dB, 1.5 kHz %.1f dB, 300 Hz %.1f dB\n", g700, g500, g1k5, g300);
	check("CW: the 700 Hz note passes (within 1 dB)", fabs(g700) < 1);
	check("CW: 1.5 kHz at least 20 dB down", g1k5 < -20);
	check("CW: 300 Hz at least 20 dB down", g300 < -20);
	check("CW: 500 Hz down at least 6 dB (about 250 Hz wide, cascaded)", g500 < -6);

	// notch: "speech" (coloured noise in bursts) plus a steady 1 kHz whistle; the whistle measured in the output as
	// its own frequency's component (in phase and quadrature), the speech kept measured as what is left
	{
		static int16_t b[160]; double ph = 0, lp = 0, ci = 0, si = 0, co = 0, so = 0, sp_in = 0, sp_left = 0;
		adsp_set(ADSP_NOTCH);
		for (int f = 0; f < 400; f++) {
			static int16_t sp[160]; static double cs[160], sn[160];
			for (int i = 0; i < 160; i++) {
				double n = gauss() * 2000; lp += 0.5 * (n - lp);
				double env = ((f / 10) % 2) ? 1 : 0.2;
				sp[i] = (int16_t)(lp * env); cs[i] = cos(ph); sn[i] = sin(ph); ph += 2 * M_PI * 1000 / 8000;
				b[i] = (int16_t)(sp[i] + 3000 * sn[i]);
				if (f >= 300) { ci += b[i] * cs[i]; si += b[i] * sn[i]; }
			}
			adsp_run(b, 160, 0);
			if (f >= 300) for (int i = 0; i < 160; i++) { co += b[i] * cs[i]; so += b[i] * sn[i]; sp_in += (double)sp[i] * sp[i]; double d = b[i]; sp_left += d * d; }
		}
		double red = 10 * log10((co * co + so * so) / (ci * ci + si * si)), keep = 10 * log10(sp_left / sp_in);
		printf("     notch: the whistle %.1f dB, the speech around it %.1f dB\n", red, keep);
		check("notch: the steady whistle at least 15 dB down", red < -15);
		check("notch: the speech kept (within 3 dB)", keep > -3 && keep < 3);
	}
	// noise reduction: an 800 Hz note in noise band-limited as the receiver's audio is (a 3 kHz low pass); in and out,
	// the note's power (its own frequency's component) against everything else, Clean against NR
	{
		double snr[2];
		for (int pass = 0; pass < 2; pass++) {
			static int16_t b[160]; double ph = 0, c = 0, sn = 0, tot = 0, l1 = 0, l2 = 0; int cnt = 0; rs = 7;
			adsp_set(pass ? ADSP_NR : ADSP_CLEAN);
			for (int f = 0; f < 300; f++) {
				for (int i = 0; i < 160; i++) { double n = gauss() * 2200; l1 += 0.75 * (n - l1); l2 += 0.75 * (l1 - l2); b[i] = (int16_t)(2000 * sin(ph + 2 * M_PI * 800 / 8000 * i) + l2); }
				adsp_run(b, 160, 0);
				if (f >= 200) for (int i = 0; i < 160; i++) { double t = ph + 2 * M_PI * 800 / 8000 * i; c += b[i] * cos(t); sn += b[i] * sin(t); tot += (double)b[i] * b[i]; cnt++; }
				ph += 2 * M_PI * 800 / 8000 * 160;
			}
			double tone = 2 * (c * c + sn * sn) / cnt;
			snr[pass] = 10 * log10(tone / (tot - tone));
		}
		printf("     noise reduction: SNR %.1f dB with Clean, %.1f dB with NR\n", snr[0], snr[1]);
		check("noise reduction: at least 4 dB better than Clean", snr[1] - snr[0] > 4);
	}
	{	// Off: nothing touched
		int16_t b[4] = { 100, -200, 300, -400 }; adsp_set(ADSP_OFF); adsp_run(b, 4, 0);
		check("Off: the audio as it came", b[0] == 100 && b[3] == -400);
	}
	{	// SSB 300-2700 Hz bandpass (cw == 2): passes 1 kHz, cuts 80 Hz and 3.5 kHz
		adsp_set(ADSP_CLEAN);
		double g80 = 0, g1k = 0, g35 = 0;
		for (int k = 0; k < 3; k++) {
			double hz = k == 0 ? 80.0 : k == 1 ? 1000.0 : 3500.0;
			double ph = 0, si = 0, so = 0; int16_t b[160]; adsp_reset();
			for (int f = 0; f < 40; f++) {
				for (int i = 0; i < 160; i++) { b[i] = (int16_t)(8000 * sin(ph)); ph += 2 * M_PI * hz / 8000; if (f >= 15) si += (double)b[i] * b[i]; }
				adsp_run(b, 160, 2);
				if (f >= 15) for (int i = 0; i < 160; i++) so += (double)b[i] * b[i];
			}
			double db = 10 * log10(so / si + 1e-12);
			if (k == 0) g80 = db; else if (k == 1) g1k = db; else g35 = db;
		}
		check("SSB BP: 1 kHz flat, 80 Hz and 3.5 kHz cut", g1k > -1.0 && g80 < -18.0 && g35 < -14.0);
	}
	{	// AM 300 Hz highpass (cw == 3): cuts 80 Hz
		adsp_set(ADSP_CLEAN); adsp_reset();
		double ph = 0, si = 0, so = 0; int16_t b[160];
		for (int f = 0; f < 40; f++) {
			for (int i = 0; i < 160; i++) { b[i] = (int16_t)(8000 * sin(ph)); ph += 2 * M_PI * 80.0 / 8000; if (f >= 15) si += (double)b[i] * b[i]; }
			adsp_run(b, 160, 3);
			if (f >= 15) for (int i = 0; i < 160; i++) so += (double)b[i] * b[i];
		}
		check("AM HP: 80 Hz cut > 18 dB", 10 * log10(so / si + 1e-12) < -18.0);
	}
	// ---- EA7JRS: NR2 (spectral), the CW widths and pitches, the blanker, the AGC, AM on 8.33 kHz channels ----
	{	// the same note in noise as above, and a "voice" (three notes coming and going at 4 Hz) in noise
		double snr[3];
		for (int pass = 0; pass < 3; pass++) {
			static int16_t b[160]; double ph = 0, c = 0, sn = 0, tot = 0, l1 = 0, l2 = 0; int cnt = 0; rs = 7;
			adsp_set(pass == 0 ? ADSP_CLEAN : pass == 1 ? ADSP_NR : ADSP_NR2);
			for (int f = 0; f < 400; f++) {
				for (int i = 0; i < 160; i++) { double n = gauss() * 2200; l1 += 0.75 * (n - l1); l2 += 0.75 * (l1 - l2); b[i] = (int16_t)(2000 * sin(ph + 2 * M_PI * 800 / 8000 * i) + l2); }
				adsp_run(b, 160, 0);
				if (f >= 300) for (int i = 0; i < 160; i++) { double t = ph + 2 * M_PI * 800 / 8000 * i; c += b[i] * cos(t); sn += b[i] * sin(t); tot += (double)b[i] * b[i]; cnt++; }
				ph += 2 * M_PI * 800 / 8000 * 160;
			}
			double tone = 2 * (c * c + sn * sn) / cnt;
			snr[pass] = 10 * log10(tone / (tot - tone));
		}
		printf("     a note in noise: SNR %.1f dB Clean, %.1f dB NR, %.1f dB NR2\n", snr[0], snr[1], snr[2]);
		// (no check: a note that never stops is noise to NR2, by design; NR and the CW filter are for it)
	}
	{	// noise alone goes down; a clean signal comes out as it went in (128 samples later)
		static int16_t b[160], in[64000], out[64000]; double l1 = 0, l2 = 0, pi = 0, po = 0; rs = 3;
		adsp_set(ADSP_NR2);
		for (int f = 0; f < 400; f++) {
			for (int i = 0; i < 160; i++) { double n = gauss() * 1500; l1 += 0.75 * (n - l1); l2 += 0.75 * (l1 - l2); b[i] = (int16_t)l2; if (f >= 300) pi += l2 * l2; }
			adsp_run(b, 160, 0);
			if (f >= 300) for (int i = 0; i < 160; i++) po += (double)b[i] * b[i];
		}
		printf("     NR2: noise alone %.1f dB\n", 10 * log10(po / pi));
		check("NR2: noise alone at least 12 dB down", 10 * log10(po / pi) < -12);
		adsp_set(ADSP_NR2);
		for (int i = 0; i < 64000; i++) { { double t = i / 8000.0, e = sin(2 * M_PI * 2 * t), w = 1 + 0.08 * sin(2 * M_PI * 0.7 * t); if (e < 0) e = 0;	/* syllables of 250 ms, pauses of 250 ms, the pitch wandering */
			in[i] = (int16_t)(e * (3000 * sin(2 * M_PI * 310 * w * t) + 2000 * sin(2 * M_PI * 930 * w * t) + 1200 * sin(2 * M_PI * 2170 * w * t))); } }
		for (int f = 0; f < 400; f++) { memcpy(b, in + f * 160, sizeof b); adsp_run(b, 160, 0); memcpy(out + f * 160, b, sizeof b); }
		double e = 0, p = 0;
		for (int i = 16000; i < 60000; i++) { double d = out[i + 256] - in[i]; e += d * d; p += (double)in[i] * in[i]; }
		printf("     NR2: a clean voice-like signal: what changed is %.1f dB below it\n", 10 * log10(e / p));
		check("NR2: a clean signal kept (the change 20 dB below it)", 10 * log10(e / p) < -20);
		// the same in noise: the error against the clean one, with and without
		double er[3];
		for (int pass = 0; pass < 3; pass++) {
			l1 = l2 = 0; rs = 11; adsp_set(pass == 1 ? ADSP_NR2 : pass ? ADSP_NR : ADSP_CLEAN); e = 0;
			for (int f = 0; f < 400; f++) {
				for (int i = 0; i < 160; i++) { double n = gauss() * 1200; l1 += 0.75 * (n - l1); l2 += 0.75 * (l1 - l2); b[i] = (int16_t)(in[f * 160 + i] + l2); }
				adsp_run(b, 160, 0); memcpy(out + f * 160, b, sizeof b);
			}
			for (int i = 16000; i < 60000; i++) { double d = out[i + (pass == 1 ? 256 : 0)] - in[i]; e += d * d; }
			er[pass] = 10 * log10(p / e);
		}
		printf("     the voice-like signal in noise, against the clean one: %.1f dB Clean, %.1f dB NR, %.1f dB NR2\n", er[0], er[2], er[1]);
		check("NR2: the voice-like signal in noise at least 5 dB closer to the clean one", er[1] - er[0] > 5);
	}
	{
		// EA7JRS (Manuel, 2026-12-22): widths {250,50,100,150,350,500} Hz = index 0..5, pitches {700,300,350,400,450,
		// 500,550,600,650,750,800,850,900,950,1000} Hz = index 0..14 (index 0 is the default of each). So 100 Hz = width 2,
		// 500 Hz = width 5, 50 Hz = width 1; 700 Hz = pitch 0, 600 = 7, 800 = 10, 300 = 1, 1000 = 14.
		adsp_cw(2, 0); double a = tone_gain(700), b2 = tone_gain(600), c2 = tone_gain(800);
		printf("     CW 100 Hz @700: 700 Hz %.1f dB, 600 Hz %.1f dB, 800 Hz %.1f dB\n", a, b2, c2);
		check("CW filter 100 Hz: the note passes, 100 Hz either side at least 7 dB down", fabs(a) < 1 && b2 < -7 && c2 < -7);	// 2.1.26: 100 Hz wide now (96 before)
		adsp_cw(5, 0); a = tone_gain(700); b2 = tone_gain(500); c2 = tone_gain(1500);
		printf("     CW 500 Hz @700: 700 Hz %.1f dB, 500 Hz %.1f dB, 1.5 kHz %.1f dB\n", a, b2, c2);
		check("CW filter 500 Hz: the note and 500 Hz pass (3 dB), 1.5 kHz at least 10 dB down", fabs(a) < 1 && b2 > -3.5 && c2 < -10);
		adsp_cw(1, 0); a = tone_gain(700); b2 = tone_gain(600); c2 = tone_gain(800);
		printf("     CW 50 Hz @700: 700 Hz %.1f dB, 600 Hz %.1f dB, 800 Hz %.1f dB\n", a, b2, c2);
		check("CW filter 50 Hz: the note passes, 100 Hz either side at least 15 dB down", fabs(a) < 1 && b2 < -15 && c2 < -15);
		adsp_cw(0, 7); a = tone_gain(600); b2 = tone_gain(700);
		adsp_cw(0, 10); c2 = tone_gain(800);
		printf("     CW pitch 600 / 800: %.1f / %.1f dB, 700 Hz on the 600 Hz note %.1f dB\n", a, c2, b2);
		check("CW pitch: 600 and 800 Hz pass on theirs", fabs(a) < 1 && fabs(c2) < 1 && b2 < -1.5);	// 2.1.26: the 250 Hz filter is 250 Hz at 600 Hz too (206 before)
		adsp_cw(0, 1); a = tone_gain(300); b2 = tone_gain(600);
		adsp_cw(0, 14); c2 = tone_gain(1000); double d2 = tone_gain(700);
		printf("     CW pitch ends: 300 Hz %.1f dB (b 600 %.1f), 1000 Hz %.1f dB (b 700 %.1f)\n", a, b2, c2, d2);
		check("CW pitch 300 and 1000 Hz pass on theirs, well off centre rejected", fabs(a) < 1 && fabs(c2) < 1 && b2 < -6 && d2 < -6);
		{	// EA7JRS (2.1.26): the width at -3 dB is the menu's at every note, not only at 700 Hz
			static const int wd[6] = { 250, 50, 100, 150, 350, 500 }, pt[15] = { 700, 300, 350, 400, 450, 500, 550, 600, 650, 750, 800, 850, 900, 950, 1000 };
			int bad = 0; double worst = 0;
			for (int p = 0; p < 15; p++) for (int w = 0; w < 6; w++) {
				adsp_cw(w, p);
				double e[2];
				for (int k = 0; k < 2; k++) {		// the lower and upper edge, by halving
					double in = pt[p], out = k ? 3999 : 1;
					for (int it = 0; it < 18; it++) { double m = (in + out) / 2; if (tone_gain(m) > -3) in = m; else out = m; }
					e[k] = (in + out) / 2;
				}
				const double err = fabs(e[1] - e[0] - wd[w]) / wd[w];
				if (err > worst) worst = err;
				if (err > 0.05 || fabs(tone_gain(pt[p])) > 0.5) { bad++; printf("     CW %d Hz @%d: %.0f Hz wide\n", wd[w], pt[p], e[1] - e[0]); }
			}
			printf("     CW widths at -3 dB, 15 notes x 6 widths: worst %.1f %% off the menu\n", 100 * worst);
			check("CW filter: the menu's width (5 %) and the note at the centre, at every pitch", bad == 0);
		}
		adsp_cw(0, 0);
		// EA7JRS: CW ZIN -- the zero-crossing tone estimate used to zero in on a station
		int z650 = zin_measure(650), z700 = zin_measure(700), z760 = zin_measure(760);
		printf("     CW ZIN: 650 -> %d, 700 -> %d, 760 -> %d Hz\n", z650, z700, z760);
		check("CW ZIN reads the received tone within 15 Hz", abs(z650 - 650) <= 15 && abs(z700 - 700) <= 15 && abs(z760 - 760) <= 15);
		check("CW ZIN gives 0 on a weak signal (no false zero-in)", zin_measure_a(700, 120) == 0);
	}
	{	// the blanker: a quiet note with a 3-sample click every 50 ms
		double pk[2];
		for (int pass = 0; pass < 2; pass++) {
			static int16_t b[160]; int n = 0; pk[pass] = 0;
			adsp_opts(pass, 0); adsp_set(ADSP_CLEAN);
			for (int f = 0; f < 100; f++) {
				for (int i = 0; i < 160; i++, n++) { b[i] = (int16_t)(1500 * sin(2 * M_PI * 440 * n / 8000)); if (n % 400 < 3) b[i] = 28000; }
				adsp_run(b, 160, 0);
				if (f >= 20) for (int i = 0; i < 160; i++) if (abs(b[i]) > pk[pass]) pk[pass] = abs(b[i]);
			}
		}
		printf("     blanker: the largest sample %.0f without, %.0f with\n", pk[0], pk[1]);
		check("blanker: the clicks gone (the note's own peak left)", pk[0] > 20000 && pk[1] < 1700);
		adsp_opts(0, 0);
	}
	{	// the AGC: a weak and a strong AM signal toward the same level
		double lv[2];
		for (int pass = 0; pass < 2; pass++) {
			static int16_t b[160]; int n = 0; lv[pass] = 0;
			adsp_opts(0, 1); adsp_set(ADSP_CLEAN);
			for (int f = 0; f < 150; f++) {
				for (int i = 0; i < 160; i++, n++) b[i] = (int16_t)((pass ? 24000 : 700) * sin(2 * M_PI * 1000 * n / 8000));
				adsp_run(b, 160, 3);
				if (f >= 100) for (int i = 0; i < 160; i++) if (abs(b[i]) > lv[pass]) lv[pass] = abs(b[i]);
			}
		}
		printf("     AGC: a 700 peak comes out at %.0f, a 24000 one at %.0f\n", lv[0], lv[1]);
		check("AGC: weak and strong within 2 dB of 8000", fabs(20 * log10(lv[0] / 8000)) < 2 && fabs(20 * log10(lv[1] / 8000)) < 2);
		adsp_opts(0, 0);
	}
	{	// AM on 8.33 kHz channels: 300-2500 Hz
		double g[3]; static const double hz[3] = { 1000, 80, 3400 };
		for (int k = 0; k < 3; k++) {
			static int16_t b[160]; double si = 0, so = 0; int n = 0;
			adsp_set(ADSP_CLEAN);
			for (int f = 0; f < 50; f++) {
				for (int i = 0; i < 160; i++, n++) { b[i] = (int16_t)(8000 * sin(2 * M_PI * hz[k] * n / 8000)); if (f >= 20) si += (double)b[i] * b[i]; }
				adsp_run(b, 160, 4);
				if (f >= 20) for (int i = 0; i < 160; i++) so += (double)b[i] * b[i];
			}
			g[k] = 10 * log10(so / si + 1e-12);
		}
		printf("     AM 8.33: 1 kHz %.1f dB, 80 Hz %.1f dB, 3.4 kHz %.1f dB\n", g[0], g[1], g[2]);
		check("AM 8.33 kHz: 1 kHz flat, 80 Hz and 3.4 kHz cut", g[0] > -1 && g[1] < -18 && g[2] < -10);
	}
	printf("adsp_test: %s\n", fails ? "FAILED" : "all passed");
	return fails != 0;
}
