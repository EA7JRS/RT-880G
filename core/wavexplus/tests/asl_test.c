// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: AllStarLink's DTMF commands and the list of the last nodes (src/asl.h)
#include <stdio.h>
#include <string.h>
#include "asl.h"

static int n_chk, bad;
static void chk(int ok, const char *what) { n_chk++; if (!ok) { bad++; printf("FAIL %s\n", what); } }
static int is(int act, uint32_t node, const uint8_t *pre, const char *want)
{
	char o[12]; int n = asl_cmd(act, node, pre, o);
	return !strcmp(o, want) && n == (int)strlen(want);
}
int main(void)
{
	uint8_t std[3] = { 0, 0, 0 }, own[3] = { 7, 1, 10 };	// own: *6 link, *0 monitor, *9 unlink
	chk(is(ASL_LINK, 2000, std, "*32000"), "link, the manual's example");
	chk(is(ASL_MONITOR, 41618, std, "*241618"), "monitor");
	chk(is(ASL_UNLINK, 41618, std, "*141618"), "unlink");
	chk(is(ASL_LINK, 412345, 0, "*3412345"), "a 6-digit node, no settings");
	chk(is(ASL_LINK, 9999999, std, "*39999999"), "7 digits");
	chk(is(ASL_LINK, 10000000, std, ""), "8 digits: nothing");
	chk(is(ASL_LINK, 0, std, "") && is(ASL_UNLINK, 0, std, ""), "no node: nothing");
	chk(is(ASL_STATUS, 0, std, "*70") && is(ASL_TIME, 0, std, "*81") && is(ASL_UNLINK_ALL, 0, std, "*71"), "the three with no node");
	chk(is(ASL_STATUS, 41618, own, "*70"), "a node and own digits change nothing there");
	chk(is(ASL_LINK, 41618, own, "*641618") && is(ASL_MONITOR, 41618, own, "*041618") && is(ASL_UNLINK, 41618, own, "*941618"), "own digits");
	{ uint8_t odd[3] = { 11, 255, 0 }; chk(is(ASL_LINK, 5, odd, "*35") && is(ASL_MONITOR, 5, odd, "*25"), "a bad saved digit: the standard one"); }
	chk(is(-1, 5, std, "") && is(ASL_NACT, 5, std, ""), "no such action");
	{ int all = 1; char o[12]; for (int a = 0; a < ASL_NACT; a++) { asl_cmd(a, ASL_NODE_MAX, own, o); for (char *p = o; *p; p++) all &= *p == '*' || (*p >= '0' && *p <= '9'); all &= strlen(o) <= 9; } chk(all, "only DTMF digits, 9 at most"); }

	uint8_t b[ASL_RECENT * 4]; memset(b, 0, sizeof b);
	chk(asl_recent_count(b) == 0, "an empty list");
	chk(asl_recent_add(b, 41618) && asl_recent_count(b) == 1 && asl_recent_get(b, 0) == 41618, "the first node");
	chk(!asl_recent_add(b, 41618) && asl_recent_count(b) == 1, "the same again: no change");
	chk(asl_recent_add(b, 2000) && asl_recent_get(b, 0) == 2000 && asl_recent_get(b, 1) == 41618, "the newest first");
	chk(asl_recent_add(b, 41618) && asl_recent_get(b, 0) == 41618 && asl_recent_get(b, 1) == 2000 && asl_recent_count(b) == 2, "one used again moves up, once in the list");
	for (uint32_t k = 1; k <= 10; k++) asl_recent_add(b, 50000 + k);
	chk(asl_recent_count(b) == ASL_RECENT && asl_recent_get(b, 0) == 50010 && asl_recent_get(b, ASL_RECENT - 1) == 50003, "8 kept, the oldest out");
	chk(!asl_recent_add(b, 0) && !asl_recent_add(b, ASL_NODE_MAX + 1), "no node and a bad one: not listed");
	memset(b, 0xFF, sizeof b);
	chk(asl_recent_count(b) == 0 && asl_recent_get(b, 0) == 0, "erased flash reads as empty");
	chk(asl_recent_get(b, -1) == 0 && asl_recent_get(b, ASL_RECENT) == 0, "out of the list");
	printf("asl: %d checks, %d failed\n", n_chk, bad);
	return bad != 0;
}
