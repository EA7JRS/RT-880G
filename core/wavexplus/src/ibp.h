// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: NCDXF / IARU International Beacon Project (IBP). 18 beacons take turns on 14.100, 18.110, 21.150, 24.930 and
// 28.200 MHz: 10 s each (the callsign at 22 WPM, then four 1 s dashes at 100 W, 10 W, 1 W and 100 mW), a 3-minute cycle
// aligned to UTC midnight; each beacon starts on 14.100 and steps up one band every slot. The same table and schedule as
// the APRS LoRa+ app (HamLayers.kt), so both show the same beacon at the same time.
// Which beacon is on the air comes from the clock (GPS): tuned to one of the five frequencies, the radio shows it with
// its locator, distance and bearing (WAVE-X+ home card, the RT-880G Operation card).
// Pure C, shared with the RT-880G firmware (core/wavexplus): copied, not edited there.
#pragma once
#include <stdint.h>

#define IBP_N    18             // beacons
#define IBP_NB   5              // bands

typedef struct { const char *call, *grid; } ibp_beacon_t;
extern const ibp_beacon_t ibp_beacons[IBP_N];   // in slot order, as www.ncdxf.org/beacon lists them
extern const uint32_t ibp_hz[IBP_NB];           // 14100000 .. 28200000
extern const char *const ibp_band_name[IBP_NB]; // "20m" .. "10m"

int ibp_band(uint32_t hz);                      // the band whose frequency is within 1 kHz of hz, or -1
int ibp_slot(uint32_t sod);                     // seconds of the UTC day -> slot 0..17 of the cycle
int ibp_on_air(int band, uint32_t sod);         // the beacon on that band now
int ibp_band_of(int beacon, uint32_t sod);      // the band that beacon is on now, or -1 (off: 13 of 18 slots)
int ibp_wait(int beacon, int band, uint32_t sod); // seconds until it starts on that band (0: on the air now)
int ibp_pos(int beacon, int32_t *lat_e5, int32_t *lon_e5); // centre of its 6-character locator; 0 if none

