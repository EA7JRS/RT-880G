// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: what may be sent where in the 2 m and 70 cm amateur bands, by the IARU band plan of the region
// (Region 1: VHF Handbook 10.03, February 2026; Region 2: its band plan of 2016; Region 3: R3-004 rev. 2, 2019). The radio's own kinds of transmission:
#pragma once
#include <stdint.h>
enum { BP_FM = 1, BP_DV = 2, BP_DATA = 4, BP_TONE = 8, BP_CW = 16 };	// FM voice, digital voice, data (APRS, SSDV, text), FM tones (CW beacon, fox, ARTS), CW A1A (EA7JRS: Mode CW)
// 1: allowed. 0: not, and *why (if given) says which segment it is. wide: 25 kHz FM. automatic: sent by the radio
// itself (beacons, digipeating). Outside the region's plan (or region 0, not known) only the ITU band is checked
// elsewhere: this answers 1.
int bandplan_ok(int region, uint32_t hz, int kind, int wide, int automatic, const char **why);
// A note instead of a refusal (for the interface): where the band plan says this kind does not go, two lines, the
// segment and what it is not for ("CW / SSB / beacons segment\nNot for FM voice in Region 1"); 0 when it goes
// there or the frequency is outside the plan. Nothing is stopped by it: band plans are voluntary in most countries
const char *bandplan_note(int region, uint32_t hz, int kind, int wide);
// EA7JRS 2.1.53: APRS Voice Alert (WB4APR): with it on, a short FM voice call on the APRS frequency, attended, with the
// Voice Alert CTCSS, is part of APRS -- so it goes out there although the data segment takes no FM voice. 1: that case
// (the frequency is the one the radio uses for APRS, or 144.800 / 144.390, the Region 1 and Region 2 ones)
static inline int bandplan_voice_alert(uint32_t hz, uint32_t aprs_hz, int kind, int automatic, int va_on)
{
	if (!va_on || automatic || kind != BP_FM) return 0;
	return hz == aprs_hz || hz == 144800000u || hz == 144390000u;
}
