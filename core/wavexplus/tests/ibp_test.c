// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// IBP (ibp.c): the schedule against the APRS LoRa+ app's (SelfTest.kt), the bands and the beacons' places
#include <stdio.h>
#include <string.h>
#include "ibp.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL %s (line %d)\n", what, __LINE__); } } while (0)

int main(int argc, char **argv)
{
	(void)argc; (void)argv;
	// the schedule: the same cases as the app's SelfTest.kt (Date0 = UTC midnight)
	CHECK(ibp_slot(0) == 0 && ibp_slot(35) == 3 && ibp_slot(180) == 0 && ibp_slot(86399) == 17, "slot");
	CHECK(!strcmp(ibp_beacons[ibp_on_air(0, 5)].call, "4U1UN") && !strcmp(ibp_beacons[ibp_on_air(1, 5)].call, "YV5B") && !strcmp(ibp_beacons[ibp_on_air(4, 5)].call, "CS3B"), "20 m 4U1UN, 17 m YV5B, 10 m CS3B at slot 0");
	CHECK(!strcmp(ibp_beacons[ibp_on_air(1, 15)].call, "4U1UN"), "4U1UN on 17 m in slot 1");
	CHECK(ibp_wait(0, 0, 5) == 0 && ibp_wait(0, 1, 5) == 5 && ibp_wait(14, 0, 5) == 135 && ibp_wait(14, 4, 5) == 0, "seconds until");
	CHECK(ibp_band_of(0, 5) == 0 && ibp_band_of(0, 15) == 1 && ibp_band_of(0, 45) == 4 && ibp_band_of(0, 55) == -1, "4U1UN climbs a band a slot, then is off");
	{ int on = 0; for (int s = 0; s < 18; s++) on += ibp_band_of(13, (uint32_t)s * 10) >= 0; CHECK(on == 5, "a beacon is on the air 5 slots of 18"); }
	CHECK(ibp_band(14100000) == 0 && ibp_band(28200500) == 4 && ibp_band(14102000) == -1 && ibp_band(7000000) == -1, "band of a frequency");
	{ int32_t la, lo; CHECK(ibp_pos(14, &la, &lo) && la > 3279000 && la < 3282000 && lo > -1722000 && lo < -1719000, "CS3B IM12jt: 32.81 N 17.21 W");
	  CHECK(ibp_pos(0, &la, &lo) && la > 4075000 && la < 4080000 && lo > -7400000 && lo < -7390000, "4U1UN FN30as near 40.77 N 73.96 W"); }

	printf("ibp: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
