/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "util.h"

uint32_t crc32_update(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    while (n--) {
        crc ^= *p++;
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static uint32_t isqrt64(uint64_t v)
{
    uint64_t r = 0, bit = 1ull << 62;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; } else r >>= 1;
        bit >>= 2;
    }
    return (uint32_t)r;
}

struct samples samples_stats(const uint16_t *v, size_t n)
{
    struct samples s = { 0xFFFF, 0, 0, 0, 0 };
    uint64_t sum = 0, sq = 0;
    if (!n) { s.min = 0; return s; }
    for (size_t i = 0; i < n; i++) {
        if (v[i] < s.min) s.min = v[i];
        if (v[i] > s.max) s.max = v[i];
        if (v[i] <= 4 || v[i] >= 4091) s.clipped++;
        sum += v[i];
        sq += (uint32_t)v[i] * v[i];
    }
    s.mean = (uint16_t)(sum / n);
    /* varianza·100 = 100·(n·Σx² − (Σx)²)/n² */
    s.rms_x10 = isqrt64((sq * n - sum * sum) * 100u / ((uint64_t)n * n));
    return s;
}

bool rx_route(uint32_t hz, uint16_t *reg33, bool *relay)
{
    /* docs/drivers/03: selector de fábrica 1.16 */
    if (hz >= 18000000u && hz <= 64000000u)         { *reg33 = 0x01; *relay = true; }
    else if (hz > 64000000u && hz < 260000000u)     { *reg33 = 0x10; *relay = false; }
    else if (hz >= 260000000u && hz <= 660000000u)  { *reg33 = 0x20; *relay = false; }
    else if (hz >= 840000000u && hz <= 1300000000u) { *reg33 = 0x02; *relay = true; }
    else return false;
    return true;
}

bool parse_u32(const char *s, uint32_t *out)
{
    uint32_t v = 0;
    if (!*s) return false;
    for (; *s; s++) {
        if (*s < '0' || *s > '9') return false;
        const uint32_t d = (uint32_t)(*s - '0');
        if (v > (0xFFFFFFFFu - d) / 10u) return false;
        v = v * 10u + d;
    }
    *out = v;
    return true;
}

const char *side_key_name(int adc)
{
    if (adc < 0) return "error";
    if (adc <= 1884) return "inferior";
    if (adc <= 2716) return "ptt2";
    if (adc <= 3541) return "superior";
    return "ninguna";
}

/* ---- NMEA ---- */
void nmea_init(struct nmea *n)
{
    uint8_t *p = (uint8_t *)n;
    for (size_t i = 0; i < sizeof *n; i++) p[i] = 0;
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* campo k-ésimo (0 = tipo); devuelve puntero dentro de la línea, acabada en 0 o ',' */
static const char *field(const char *s, unsigned k)
{
    while (k && *s) if (*s++ == ',') k--;
    return k ? "" : s;
}

static uint8_t small_num(const char *s)
{
    unsigned v = 0;
    while (*s >= '0' && *s <= '9' && v < 100) v = v * 10u + (unsigned)(*s++ - '0');
    return (uint8_t)(v > 99 ? 99 : v);
}

static bool contains(const char *s, const char *what)
{
    for (; *s; s++) {
        size_t i = 0;
        while (what[i] && s[i] == what[i]) i++;
        if (!what[i]) return true;
    }
    return false;
}

static void sentence(struct nmea *n)
{
    char *s = n->line;
    unsigned len = n->len;
    if (len < 9 || s[len - 3] != '*') { n->bad_sum++; return; }
    const int hi = hexval(s[len - 2]), lo = hexval(s[len - 1]);
    uint8_t sum = 0;
    for (unsigned i = 0; i < len - 3; i++) sum ^= (uint8_t)s[i];
    if (hi < 0 || lo < 0 || sum != (uint8_t)(hi * 16 + lo)) { n->bad_sum++; return; }
    s[len - 3] = 0;
    n->good++;

    bool known = false;
    for (unsigned i = 0; i < n->n_talkers; i++)
        known |= n->talkers[i][0] == s[0] && n->talkers[i][1] == s[1];
    if (!known && n->n_talkers < 4) {
        n->talkers[n->n_talkers][0] = s[0];
        n->talkers[n->n_talkers][1] = s[1];
        n->talkers[n->n_talkers++][2] = 0;
    }
    if (s[2] == 'G' && s[3] == 'G' && s[4] == 'A') {
        n->fix = small_num(field(s, 6));
        n->used = small_num(field(s, 7));
    } else if (s[2] == 'G' && s[3] == 'S' && s[4] == 'V') {
        const uint8_t v = small_num(field(s, 3));
        n->gsv_seen++;
        if (v > n->in_view) n->in_view = v;      /* máximo de una constelación */
    } else if (contains(s, "ANTENNA OK"))    n->antenna = 1;
    else if (contains(s, "ANTENNA OPEN"))    n->antenna = 2;
    else if (contains(s, "ANTENNA SHORT"))   n->antenna = 3;
}

void nmea_byte(struct nmea *n, uint8_t c)
{
    if (c == '$') { n->in_line = true; n->len = 0; return; }
    if (!n->in_line) return;
    if (c == '\r' || c == '\n') {
        n->line[n->len] = 0;
        n->in_line = false;
        sentence(n);
        return;
    }
    if (c < 0x20 || c > 0x7E || n->len >= sizeof n->line - 1) {
        n->in_line = false;
        n->too_long++;
        return;
    }
    n->line[n->len++] = (char)c;
}
