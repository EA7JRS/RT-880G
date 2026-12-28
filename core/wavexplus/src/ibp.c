// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: NCDXF / IARU International Beacon Project (ibp.h)
#include "ibp.h"

const ibp_beacon_t ibp_beacons[IBP_N] = {
	{ "4U1UN", "FN30as" }, { "VE8AT", "CP38gh" }, { "W6WX", "CM97bd" },
	{ "KH6RS", "BL10ts" }, { "ZL6B", "RE78tw" }, { "VK6RBP", "OF87av" },
	{ "JA2IGY", "PM84jk" }, { "RR9O", "NO14kx" }, { "VR2B", "OL72bg" },
	{ "4S7B", "MJ96wv" }, { "ZS6DN", "KG33xi" }, { "5Z4B", "KI88kv" },
	{ "4X6TU", "KM72jb" }, { "OH2B", "KP20eh" }, { "CS3B", "IM12jt" },
	{ "LU4AA", "GF05tj" }, { "OA4B", "FH17mw" }, { "YV5B", "FK60nd" },
};
const uint32_t ibp_hz[IBP_NB] = { 14100000u, 18110000u, 21150000u, 24930000u, 28200000u };
const char *const ibp_band_name[IBP_NB] = { "20m", "17m", "15m", "12m", "10m" };
static const uint8_t ibp_off[IBP_NB] = { 0, 17, 16, 15, 14 };  // the beacon on band k started k slots earlier

int ibp_band(uint32_t hz)
{
	for (int k = 0; k < IBP_NB; k++) if (hz + 1000u >= ibp_hz[k] && hz <= ibp_hz[k] + 1000u) return k;
	return -1;
}
int ibp_slot(uint32_t sod) { return (int)(sod % 86400u % 180u / 10u); }
int ibp_on_air(int band, uint32_t sod) { return band < 0 || band >= IBP_NB ? -1 : (ibp_slot(sod) + ibp_off[band]) % IBP_N; }
int ibp_band_of(int beacon, uint32_t sod)
{
	for (int k = 0; k < IBP_NB; k++) if (ibp_on_air(k, sod) == beacon) return k;
	return -1;
}
int ibp_wait(int beacon, int band, uint32_t sod)
{
	if (beacon < 0 || beacon >= IBP_N || band < 0 || band >= IBP_NB) return -1;
	const int slot = (beacon - ibp_off[band] + 2 * IBP_N) % IBP_N, s = ibp_slot(sod);
	if (slot == s) return 0;
	const int sec = (int)(sod % 86400u % 180u);
	return ((slot * 10 - sec) % 180 + 180) % 180;
}
int ibp_pos(int beacon, int32_t *lat_e5, int32_t *lon_e5)
{
	if (beacon < 0 || beacon >= IBP_N) return 0;
	const char *g = ibp_beacons[beacon].grid;
	const int a = g[0] - 'A', b = g[1] - 'A', c = g[2] - '0', d = g[3] - '0', e = (g[4] | 0x20) - 'a', f = (g[5] | 0x20) - 'a';
	if (a < 0 || a > 17 || b < 0 || b > 17 || c < 0 || c > 9 || d < 0 || d > 9 || e < 0 || e > 23 || f < 0 || f > 23) return 0;
	// in 1e-5 degrees: field 20 x 10, square 2 x 1, subsquare 5' x 2.5', and half a subsquare to its centre
	*lon_e5 = -18000000 + a * 2000000 + c * 200000 + e * 200000 / 24 + 100000 / 24;
	*lat_e5 = -9000000 + b * 1000000 + d * 100000 + f * 100000 / 24 + 50000 / 24;
	return 1;
}
