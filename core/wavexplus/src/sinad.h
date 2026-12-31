// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the SINAD meter (Settings > Cable = Debug log). A signal generator sends a carrier with a 1 kHz tone;
// over each second of receive audio (8000 samples at 8 kHz) this takes the exact 1 kHz component out (a 1 kHz tone is
// 8 samples a cycle, so 1000 whole cycles a second) and gives (signal + noise + distortion) / (noise + distortion) in
// dB, plain and psophometric (ITU-T O.41 weighting, the ETSI criterion: an IIR fit within 0.3 dB, 50-3500 Hz). The
// sensitivity is the lowest RF level that gives 12 dB (plain) or 20 dB (psophometric). Integer only (no FPU, no libc).
#pragma once
#include <stdint.h>
#define SINAD_N 8000
typedef struct {
	int32_t sinad10;	// SINAD, tenths of dB (plain)
	int32_t psof10;		// SINAD, tenths of dB, O.41-weighted
	int32_t tone_pct;	// the 1 kHz tone's share of the audio power, %: under 20 there is no tone to measure
	int32_t rms;		// the audio's rms (sample units)
} sinad_res_t;
void sinad_reset(void);
int sinad_feed(const int16_t *x, int n, sinad_res_t *r);	// 1 when a second is complete and r is filled
int32_t sinad_db10(uint64_t num, uint64_t den);		// 10*log10(num/den) in tenths of dB (num, den > 0)
