/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "policy.h"
#include "util.h"

static unsigned long checks, fails;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("%s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static void feed(struct nmea *n, const char *s) { while (*s) nmea_byte(n, (uint8_t)*s++); }

int main(void)
{
    CHECK(crc32_update(0, (const uint8_t *)"123456789", 9) == 0xCBF43926u);
    CHECK(crc32_update(crc32_update(0, (const uint8_t *)"1234", 4), (const uint8_t *)"56789", 5) == 0xCBF43926u);

    /* Todas las escrituras posibles a los dos chips de radio */
    for (unsigned c = 0; c < 2; c++) for (unsigned r = 0; r < 256; r++) for (unsigned v = 0; v < 65536; v++) {
        const bool p = policy_bk((enum bk_chip)c, (uint8_t)r, (uint16_t)v);
        if (r > 0x7F) CHECK(!p);
        if (!p) continue;
        if (r == 0x30) CHECK(!(v & 0x0E));
        if (r == 0x3D) CHECK(!c && (v == 0 || v == 0x2AAB));
        if (r == 0x7E) CHECK(!c && (v & 0x0FFF) == 0x002E);      /* el filtro del micrófono, como de fábrica */
        if (r == 0x73) CHECK(!c);
        if (r == 0x2B) CHECK(!c && (v == 0xC000 || (v & 0xF8FF) == 0xC000));      /* los filtros del transmisor, como de fábrica */
        if (r == 0x33) CHECK(!(v & ~(c ? 0u : 0x33u)));
        if (r == 0x36) CHECK(v == 0x7F);
        CHECK(r != 0x40 && r != 0x50 && r != 0x58 && r != 0x5F && r != 0x7D);
    }
    for (unsigned r = 0; r < 256; r++) for (unsigned v = 0; v < 65536; v++)
        if (policy_cmx((uint8_t)r, (uint16_t)v)) { CHECK(r != 0xE3 && r != 0xE8); if (r == 0xE1) CHECK(!v); }
    for (unsigned c = 0; c < 256; c++) CHECK(policy_nor((uint8_t)c) == (c == 3 || c == 5 || c == 0x35 || c == 0x15 || c == 0x48 || c == 0x9F || c == 0xAB));
    CHECK(!policy_pin(P_HF_TX_PWR, true) && !policy_pin(P_TX_2950, true) && !policy_pin(P_MIC_SEL, true) && !policy_pin(P_MODEM_TX, false));
    CHECK(policy_pin(P_HF_TX_PWR, false) && policy_pin(P_TX_2950, false) && policy_pin(P_MODEM_TX, true));

    /* Rutas: ninguna usa los bits de TX; huecos y bordes */
    uint16_t r33 = 0; bool relay = false;
    for (uint32_t f = 0; f < 1400000000u; f += 12500u) if (rx_route(f, &r33, &relay)) CHECK(policy_bk(BK_A, 0x33, r33) && r33);
    CHECK(!rx_route(17999999, &r33, &relay) && !rx_route(660000001, &r33, &relay) && !rx_route(839999999, &r33, &relay) && !rx_route(1300000001, &r33, &relay));
    CHECK(rx_route(64000000, &r33, &relay) && r33 == 1 && relay);
    CHECK(rx_route(260000000, &r33, &relay) && r33 == 0x20 && !relay);

    uint32_t u = 0;
    CHECK(parse_u32("4294967295", &u) && u == 4294967295u);
    CHECK(!parse_u32("4294967296", &u) && !parse_u32("", &u) && !parse_u32("1a", &u) && !parse_u32("-1", &u) && !parse_u32(" 1", &u));

    uint16_t s[2048];
    for (int i = 0; i < 2048; i++) s[i] = (uint16_t)lround(2048 + 1000 * sin(2 * M_PI * 1000 * i / 8000.0));
    struct samples q = samples_stats(s, 2048);
    CHECK(q.min == 1048 && q.max == 3048 && q.mean == 2048 && abs((int)q.rms_x10 - 7071) < 10 && !q.clipped);
    for (int i = 0; i < 2048; i++) s[i] = i & 1 ? 4095 : 0;
    q = samples_stats(s, 2048);
    CHECK(q.clipped == 2048 && q.rms_x10 == 20475);
    q = samples_stats(s, 0); CHECK(q.min == 0 && q.max == 0);

    CHECK(!strcmp(side_key_name(1308), "inferior") && !strcmp(side_key_name(2458), "ptt2"));
    CHECK(!strcmp(side_key_name(2987), "superior") && !strcmp(side_key_name(4095), "ninguna") && !strcmp(side_key_name(-1), "error"));

    struct nmea n;
    nmea_init(&n);
    feed(&n, "ruido$GPGGA,092750.000,5321.6802,N,00630.3372,W,1,8,1.03,61.7,M,55.2,M,,*76\r\n");
    CHECK(n.good == 1 && n.fix == 1 && n.used == 8 && !strcmp(n.talkers[0], "GP"));
    feed(&n, "$GPGGA,092750.000,5321.6802,N,00630.3372,W,1,9,1.03,61.7,M,55.2,M,,*76\r\n");
    CHECK(n.good == 1 && n.bad_sum == 1 && n.used == 8);
    feed(&n, "$\r\n$*00\r\n$GP*\r\n"); CHECK(n.good == 1 && n.bad_sum == 4);
    for (int i = 0; i < 300; i++) nmea_byte(&n, i ? 'A' : '$');
    CHECK(n.too_long == 1);
    srand(880);
    static const char al[] = "$GPNSVA,*0123456789\r\n";
    for (long i = 0; i < 5000000; i++) nmea_byte(&n, i & 1 ? (uint8_t)al[(unsigned)rand() % (sizeof al - 1)] : (uint8_t)rand());

    printf("PC: %lu comprobaciones, %lu fallos\n", checks, fails);
    return fails != 0;
}
