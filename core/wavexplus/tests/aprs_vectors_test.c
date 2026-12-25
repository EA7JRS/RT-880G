// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// tests/aprs.tsv (the file of EA7JRS/aprs-core, the same for every device) through the parser, and what is written read back (positions in the three formats, IL2P).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aprs_fmt.h"
#include "ax25.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const char *const types[] = { "none", "pos", "mice", "object", "item", "status", "msg", "ack", "rej", "bulletin", "wx", "telem", "query", "other" };

static int frame(const char *dst, const char *info, uint8_t *f)
{
	int n = 0;
	ax25_put_addr(f, dst, 0, 0, 0); ax25_put_addr(f + 7, "EA7ZZZ", 0, 1, 0);
	f[14] = 0x03; f[15] = 0xF0;
	for (const char *s = info; *s; ) {
		unsigned v;
		if (s[0] == '\\' && s[1] == 'x' && sscanf(s + 2, "%2x", &v) == 1) { f[16 + n++] = (uint8_t)v; s += 4; }
		else f[16 + n++] = (uint8_t)*s++;
	}
	return 16 + n;
}
static void text(char *o, const char *s) { while (*s) { *o++ = *s == ' ' ? '_' : *s; s++; } *o = 0; }
// a number as the vector has it: value, whether there is one, the tolerance
static int number(const char *want, double v, int have, double tol)
{
	if (!strcmp(want, "-")) return !have;
	return have && fabs(atof(want) - v) <= tol + 1e-9;
}
static int one(const char *k, const char *want, const aprs_pkt_t *p)
{
	char t[80]; const char *got = 0;
	if (!strcmp(k, "type")) got = types[p->type];
	else if (!strcmp(k, "mice")) got = p->mice < MICE_N ? aprs_mice_names[p->mice] : "?";
	else if (!strcmp(k, "src")) got = p->src;
	else if (!strcmp(k, "to")) got = p->to;
	else if (!strcmp(k, "id")) got = p->id;
	else if (!strcmp(k, "ackid")) got = p->ackid;
	else if (!strcmp(k, "name")) got = p->name;
	else if (!strcmp(k, "text")) got = p->text;
	else if (!strcmp(k, "sym")) { t[0] = p->sym_t; t[1] = p->sym_c; t[2] = 0; return !strcmp(t, want); }
	if (got) { text(t, got); return !strcmp(t, want); }
	if (!strcmp(k, "lat")) return number(want, p->lat / 1e5, p->lat != APRS_NOPOS, 0.00002);
	if (!strcmp(k, "lon")) return number(want, p->lon / 1e5, p->lon != APRS_NOPOS, 0.00002);
	if (!strcmp(k, "course")) return number(want, p->course, p->course >= 0, 0);
	if (!strcmp(k, "speed")) return number(want, p->speed, p->speed != -1, 1);
	if (!strcmp(k, "alt")) return number(want, p->alt, p->alt != APRS_NOALT, 1);
	if (!strcmp(k, "amb")) return number(want, p->amb, 1, 0);
	if (!strcmp(k, "killed")) return number(want, p->killed, 1, 0);
	if (!strcmp(k, "msgcap")) return number(want, p->msg_cap, 1, 0);
	if (!strcmp(k, "emergency")) return number(want, p->emergency, 1, 0);
	if (!strcmp(k, "wdir")) return number(want, p->wx_dir, p->wx_dir >= 0, 0);
	if (!strcmp(k, "wind")) return number(want, p->wx_wind, p->wx_wind >= 0, 1);
	if (!strcmp(k, "gust")) return number(want, p->wx_gust, p->wx_gust >= 0, 1);
	if (!strcmp(k, "hum")) return number(want, p->wx_hum, p->wx_hum >= 0, 0);
	if (!strcmp(k, "temp")) return number(want, p->wx_temp / 10.0, p->wx_temp != APRS_NOTEMP, 0.1);
	if (!strcmp(k, "press")) return number(want, p->wx_press / 10.0, p->wx_press >= 0, 0.1);
	if (!strcmp(k, "rain")) return number(want, p->wx_rain / 10.0, p->wx_rain >= 0, 0.1);
	if (!strcmp(k, "phgkm")) return number(want, p->phg_km, p->phg_km > 0, 1);
	if (!strcmp(k, "tseq")) return number(want, p->tl_seq, p->telem > 0, 0);
	if (!strcmp(k, "ta1")) return number(want, p->tl_a[0], p->telem > 0, 0);
	return -1;
}
static void vectors(const char *path)
{
	FILE *f = fopen(path, "r");
	CHECK(f, "%s", path);
	if (!f) return;
	char line[1024]; int cases = 0;
	while (fgets(line, sizeof line, f)) {
		if (line[0] == '#' || line[0] == '\n') continue;
		line[strcspn(line, "\n")] = 0;
		char *c[4]; int nc = 0;
		for (char *s = line; s && nc < 4; ) { c[nc++] = s; s = strchr(s, '\t'); if (s) *s++ = 0; }
		CHECK(nc == 4, "%s: %d columns", c[0], nc);
		if (nc != 4) continue;
		uint8_t fr[600]; aprs_pkt_t p;
		CHECK(aprs_parse(fr, frame(c[1], c[2], fr), &p), "%s: no frame", c[0]);
		cases++;
		for (char *s = strtok(c[3], " "); s; s = strtok(0, " ")) {
			char *e = strchr(s, '='); if (!e) { CHECK(0, "%s: %s", c[0], s); continue; }
			*e = 0;
			int r = one(s, e + 1, &p);
			CHECK(r == 1, "%s: %s is not %s%s (type %s, text '%s')", c[0], s, e + 1, r < 0 ? " (unknown key)" : "", types[p.type], p.text);
		}
	}
	fclose(f);
	printf("%s: %d cases\n", path, cases);
}

static void back(int fmt, int32_t lat, int32_t lon, int dao, int amb, aprs_pkt_t *p)
{
	aprs_pos_t q = { lat, lon, -1, -1, APRS_NOALT, '/', '>', 0, (uint8_t)dao, 0, "", (uint8_t)amb };
	char info[100], dst[8] = "APRS"; uint8_t f[200];
	int n = aprs_info_pos(&q, fmt, info, sizeof info, dst);
	ax25_put_addr(f, dst, 0, 0, 0); ax25_put_addr(f + 7, "EA7ZZZ", 0, 1, 0); f[14] = 0x03; f[15] = 0xF0;
	memcpy(f + 16, info, (size_t)n);
	aprs_parse(f, 16 + n, p);
}
static void positions(void)
{
	static const double half[4] = { 0.005 / 60, 0.00001, 0.005 / 60, 0.0005 / 60 };	// plain, compressed, Mic-E, plain with DAO
	unsigned r = 1; int moved = 0, far = 0;
	for (int i = 0; i < 40000; i++) {
		r = r * 1103515245u + 12345u; int32_t la = (int32_t)(r % 18000001u) - 9000000;
		r = r * 1103515245u + 12345u; int32_t lo = (int32_t)(r % 36000001u) - 18000000;
		if (i < 4) { la = i & 1 ? 9000000 : -9000000; lo = i & 2 ? 18000000 : -18000000; }
		for (int m = 0; m < 4; m++) {
			aprs_pkt_t a, b; int fmt = m == 3 ? FMT_PLAIN : m, edge = m == FMT_MICE && (lo > 17999000 || lo < -17999000);
			back(fmt, la, lo, m == 3, 0, &a);
			if (abs(a.lat - la) > half[m] * 1e5 + 2 || (!edge && abs(a.lon - lo) > half[m] * 1e5 + 2)) far++;
			back(fmt, a.lat, a.lon, m == 3, 0, &b);
			if (m < 3 ? b.lat != a.lat || b.lon != a.lon : abs(b.lat - a.lat) > 2 || abs(b.lon - a.lon) > 2) moved++;
		}
	}
	CHECK(!far, "positions off by more than half a step: %d", far);
	CHECK(!moved, "positions that move when written again: %d", moved);
	aprs_pkt_t p;
	back(FMT_PLAIN, 3699999, -599999, 0, 0, &p); CHECK(p.lat == 3700000 && p.lon == -600000, "59.999 minutes carry to the degree: %d %d", p.lat, p.lon);
	back(FMT_PLAIN, 3653999, -629999, 1, 2, &p); CHECK(p.amb == 2 && p.lat == 3653333 && !p.text[0], "ambiguity: cut, and no DAO: %d", p.lat);
}
static void il2p(void)	// type 1: the CRC is right for the frame the receiver rebuilds, whatever C bits the caller left
{
	for (int c = 0; c < 4; c++) {
		uint8_t f[200], g[200], o[260], h[IL2P_HDR], out[340]; int fx = 0;
		int n = ax25_from_tnc2("EA7JRS-9>APLJRT:!3631.80N/00617.00W>hola", f, sizeof f);
		if (c & 1) f[6] |= 0x80;
		if (c & 2) f[13] |= 0x80;
		int m = il2p_encode(f, n, o, sizeof o);
		CHECK(m && il2p_header(o, h) == 0, "IL2P header");
		int sz = il2p_payload_size(h);
		int l = il2p_decode(h, o + IL2P_HDR_ALL, o + IL2P_HDR_ALL + sz, out, sizeof out, &fx);
		memcpy(g, f, (size_t)n); ax25_normalize(g, n);
		CHECK(l == n && !memcmp(out, g, (size_t)n), "IL2P frame, C bits %d", c);
		// one byte wrong in the payload: the Reed-Solomon code puts it right, and then the CRC has to agree
		o[IL2P_HDR_ALL + 3] ^= 0x55; fx = 0;
		CHECK(il2p_decode(h, o + IL2P_HDR_ALL, o + IL2P_HDR_ALL + sz, out, sizeof out, &fx) == n, "IL2P with an error, C bits %d", c);
	}
}
int main(int argc, char **argv)
{
	vectors(argc > 1 ? argv[1] : "tests/aprs.tsv");
	positions();
	il2p();
	printf("vectors_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
