// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the installer's satellite blob ("WXTL": name 0-14, TLE line 1 at 16, line 2 at 86; tools/flasher-template.html
// packTleBlob) is read by the firmware's sats_init (src/sats.c). This pins that contract so a packing change can't break
// the SAT list silently (field report ZP5DXS: satellites would not load).
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "sats.h"
double m_sin(double x){return sin(x);} double m_cos(double x){return cos(x);} double m_sqrt(double x){return sqrt(x);}
double m_atan2(double y,double x){return atan2(y,x);} double m_asin(double x){return asin(x);}
double m_fmod(double x,double y){return fmod(x,y);} double m_cbrt(double x){return cbrt(x);} double m_fabs(double x){return fabs(x);}
double m_acos(double x){return acos(x);} double m_tan(double x){return tan(x);} double m_floor(double x){return floor(x);}
#define FLASH_TLE 0xFB0000u
static uint8_t blob[4096];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_TLE || a + n > FLASH_TLE + sizeof blob) return 0; memcpy(b, blob + (a - FLASH_TLE), n); return 1; }
static void pack(const char *name, const char *l1, const char *l2, int count) {	// exactly as packTleBlob does
	memset(blob, 0, sizeof blob);
	blob[0] = 'W'; blob[1] = 'X'; blob[2] = 'T'; blob[3] = 'L'; blob[4] = (uint8_t)count; blob[8] = 176;
	for (int k = 0; k < count; k++) { uint8_t *r = blob + 16 + 176 * k;
		for (int i = 0; i < 15 && name[i]; i++) r[i] = (uint8_t)name[i];
		for (int i = 0; i < 70 && l1[i]; i++) r[16 + i] = (uint8_t)l1[i];
		for (int i = 0; i < 70 && l2[i]; i++) r[86 + i] = (uint8_t)l2[i]; }
}
int main(void) {
	const char *l1 = "1 25544U 98067A   26339.00491399  .00008056  00000-0  15037-3 0  9996";
	const char *l2 = "2 25544  51.6302 174.7198 0007324  96.2338 263.9486 15.49722988598233";
	pack("ISS", l1, l2, 2);
	sats_init();
	int ok = nsats == 2;
	printf("%s  installer WXTL blob parsed by sats_init (nsats=%d)\n", ok ? "ok  " : "FAIL", nsats);
	printf(ok ? "tle_blob_test: PASS\n" : "tle_blob_test: FAILED\n");
	return ok ? 0 : 1;
}
