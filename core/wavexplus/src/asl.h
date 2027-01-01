// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: AllStarLink from the keypad. A node is told what to do in DTMF on its own frequency: "*3" and a node
// number links to it, "*2" links to listen only, "*1" unlinks, "*70" says what is linked, "*81" the time, "*71"
// unlinks all (AllStarLink's manual, "Standard commands"). A node's owner can change the digit after the star of
// the first three (rpt.conf): they are kept as settings. This file is the rule alone: the text to send and the list
// of the last nodes; the screen is in extras.inc and the test in tests/asl_test.c.
#ifndef ASL_H
#define ASL_H
#include <stdint.h>

enum { ASL_LINK, ASL_MONITOR, ASL_UNLINK, ASL_STATUS, ASL_TIME, ASL_UNLINK_ALL, ASL_NACT };
#define ASL_RECENT 8		// the last nodes, 4 bytes each (little endian), the newest first; 0 none
#define ASL_NODE_MAX 9999999u	// 7 digits: the public nodes have 5 or 6, private ones 4
#define ASL_BYTES (ASL_RECENT * 4 + 3)	// in the saved record: the nodes, then the three digits (0: the standard one)

static inline int asl_needs_node(int act) { return act == ASL_LINK || act == ASL_MONITOR || act == ASL_UNLINK; }

// the digit after the star for link, monitor, unlink: the saved one (kept as digit + 1) or the standard 3, 2, 1
static inline char asl_digit(int act, const uint8_t pre[3])
{
	static const char std[3] = { '3', '2', '1' };
	uint8_t v = pre ? pre[act] : 0;
	return v >= 1 && v <= 10 ? (char)('0' + v - 1) : std[act];
}

// the DTMF text of an action; 0 when it needs a node and there is none (or it is too long). out: 12 bytes
static inline int asl_cmd(int act, uint32_t node, const uint8_t pre[3], char out[12])
{
	int n = 0;
	out[0] = 0;
	if (act < 0 || act >= ASL_NACT) return 0;
	out[n++] = '*';
	if (asl_needs_node(act)) {
		char d[8]; int k = 0;
		if (!node || node > ASL_NODE_MAX) { out[0] = 0; return 0; }
		out[n++] = asl_digit(act, pre);
		while (node) { d[k++] = (char)('0' + node % 10); node /= 10; }
		while (k) out[n++] = d[--k];
	} else {
		const char *s = act == ASL_STATUS ? "70" : act == ASL_TIME ? "81" : "71";
		out[n++] = s[0]; out[n++] = s[1];
	}
	out[n] = 0;
	return n;
}

static inline uint32_t asl_recent_get(const uint8_t *b, int i)
{
	if (i < 0 || i >= ASL_RECENT) return 0;
	b += i * 4;
	uint32_t v = (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
	return v <= ASL_NODE_MAX ? v : 0;
}
static inline void asl_recent_put(uint8_t *b, int i, uint32_t v) { b += i * 4; b[0] = (uint8_t)v; b[1] = (uint8_t)(v >> 8); b[2] = (uint8_t)(v >> 16); b[3] = (uint8_t)(v >> 24); }
static inline int asl_recent_count(const uint8_t *b) { int n = 0; while (n < ASL_RECENT && asl_recent_get(b, n)) n++; return n; }

// a node just used goes first; it is there once. 1: the list changed (to be saved)
static inline int asl_recent_add(uint8_t *b, uint32_t node)
{
	uint32_t v[ASL_RECENT]; int n = 0;
	if (!node || node > ASL_NODE_MAX) return 0;
	if (asl_recent_get(b, 0) == node) return 0;
	v[n++] = node;
	for (int i = 0; i < ASL_RECENT && n < ASL_RECENT; i++) { uint32_t x = asl_recent_get(b, i); if (!x) break; if (x != node) v[n++] = x; }
	for (int i = 0; i < ASL_RECENT; i++) asl_recent_put(b, i, i < n ? v[i] : 0);
	return 1;
}
#endif
