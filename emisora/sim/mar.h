/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "rds.h"
/* Radio comercial: una emisora inventada en 98,0 MHz. Cada llamada, un grupo RDS, como los daría el SI4732.
 * trafico: 1, está dando un aviso de tráfico */
/* Las emisoras que encontraría la búsqueda. Solo la de 98,0 MHz lleva RDS */
static uint32_t demo_busca(uint32_t hz, int dir)
{
	static const uint32_t e[] = { 91600000u, 98000000u, 101100000u, 105600000u };
	if (dir > 0) { for (int i = 0; i < 4; i++) if (e[i] > hz) return e[i]; return e[0]; }
	for (int i = 3; i >= 0; i--) if (e[i] < hz) return e[i];
	return e[3];
}
static uint16_t dos(const char *c) { return (uint16_t)((unsigned char)c[0] << 8 | (unsigned char)c[1]); }
static void demo_rds(uint32_t k, int trafico)
{
	static const char ps[] = "MAR  FM ", rt[] = "Now playing: Sea Breeze, by The Tide Callers. Requests: 555 0100", on[2][9] = { "MAR NEWS", "MAR GOLD" };
	static const uint16_t af[4] = { 230 << 8 | 41, 56 << 8 | 79, 130 << 8 | 155, 181 << 8 | 205 };    /* seis: 91,6 93,1 95,4 100,5 103,0 y 105,6 MHz, y relleno */
	const uint16_t pi = 0xE21A, b = (uint16_t)(1 << 10 | 10 << 5 | (trafico ? 1 << 4 : 0));        /* con avisos de tráfico; POP */
	const unsigned f = k % 42;
	if (f < 16) rds_group(0, pi, (uint16_t)(b | f / 4), af[(f / 4 + f / 2 % 2 * 2) % 4], dos(ps + f / 4 * 2));          /* 0A: nombre y frecuencias alternativas */
	else if (f < 32) rds_group(0, pi, (uint16_t)(0x2000 | b | (f - 16)), dos(rt + (f - 16) * 4), dos(rt + (f - 16) * 4 + 2));   /* 2A: texto */
	else {          /* 14A: otras dos emisoras de la misma cadena */
		const unsigned cual = k / 42 % 2, q = (f - 32) / 2;     /* cada parte, dos veces */
		rds_group(0, pi, (uint16_t)(0xE000 | (b & ~0x10u) | (f & 1) << 4 | (q < 4 ? q : 5)), q < 4 ? dos(on[cual] + q * 2) : (uint16_t)(41 << 8 | (cual ? 155 : 79)), (uint16_t)(0xE21B + cual));
	}
}
/* SCOPE: lo que habría en el aire alrededor de 145 MHz. Unas emisoras fijas y otras que van y vienen. */
static int demo_espectro(uint32_t hz, uint32_t pasada)
{
	static const struct { uint32_t hz; int16_t dbm; uint16_t ancho; uint8_t cada, dura; } e[] = {
		{ 145775000u, -68, 7000, 1, 1 }, { 145800000u, -97, 6000, 9, 5 }, { 144800000u, -82, 7000, 4, 1 }, { 145500000u, -101, 6000, 7, 4 },
		{ 145612500u, -88, 6000, 1, 1 }, { 145337500u, -109, 5000, 1, 1 }, { 145987500u, -93, 6000, 11, 6 }, { 144950000u, -112, 5000, 1, 1 },
		{ 433500000u, -84, 7000, 1, 1 }, { 121500000u, -99, 5000, 1, 1 }, { 156800000u, -90, 7000, 5, 2 },
	};
	uint32_t r = (hz / 250u) * 2654435761u + pasada * 40503u;
	r ^= r >> 13; r *= 1274126177u; r ^= r >> 16;
	int d = -125 + (int)(r % 6);
	for (unsigned i = 0; i < sizeof e / sizeof *e; i++) {
		const uint32_t lejos = hz > e[i].hz ? hz - e[i].hz : e[i].hz - hz;
		if (pasada % e[i].cada >= e[i].dura || lejos > 4u * e[i].ancho) continue;
		const int s = e[i].dbm - (int)(lejos * 28u / e[i].ancho) + (int)(r >> 8) % 3 - 1;
		if (s > d) d = s;
	}
	return d;
}
#include <string.h>
#include "analog.h"
#include "b406.h"
#include "dsc.h"
#include "satelites.h"
#include "vor.h"
#include "vorid.h"

/* ---- lo que se oiría en la mar: buques y balizas inventados (MMSI 224 0000xx), y un pase de la ISS sobre Cádiz ---- */
static int demo_mmsi(uint8_t *s, int i, uint32_t v) { v *= 10; for (int k = 4; k >= 0; k--) { s[i + k] = (uint8_t)(v % 100); v /= 100; } return i + 5; }
static void demo_dsc(uint8_t *s, int n) { uint8_t e = 0; for (int k = 1; k < n; k++) e ^= s[k]; s[n] = e; dsc_inject(s, n + 1); }
static void demo_dsc_cual(int cual)
{
	uint8_t s[40]; int i = 0;
	if (cual == 0) {        /* socorro: inundación, 36 22 N 6 31 W a las 14:20 */
		static const uint8_t r[] = { 13, 62, 20, 6, 31, 14, 20, 100, 127 };
		s[i++] = 112; s[i++] = 112; i = demo_mmsi(s, i, 224000012); s[i++] = 101; memcpy(s + i, r, sizeof r); i += (int)sizeof r;
	} else if (cual == 1) { /* llamada a 224000099, al canal 06 */
		static const uint8_t r[] = { 100, 126, 90, 0, 6, 126, 126, 126, 117 };
		s[i++] = 120; s[i++] = 120; i = demo_mmsi(s, i, 224000099); s[i++] = 100; i = demo_mmsi(s, i, 2241022); memcpy(s + i, r, sizeof r); i += (int)sizeof r;
	} else {                /* a todos los buques: seguridad, canal 10 */
		static const uint8_t r[] = { 100, 126, 90, 0, 10, 126, 126, 126, 127 };
		s[i++] = 116; s[i++] = 116; s[i++] = 108; i = demo_mmsi(s, i, 2241023); memcpy(s + i, r, sizeof r); i += (int)sizeof r;
	}
	demo_dsc(s, i);
}
static void demo_406(int prueba)
{
	uint8_t b[144];
	b406_build_mmsi(b, 224, prueba ? 77 : 34, prueba ? 0 : 3641000, prueba ? 0 : -641500, !prueba, prueba);
	b406_inject(b, 144);
}
static const char *const demo_tle[][3] = {
	{ "ISS", "1 25544U 98067A   26339.00491399  .00008056  00000-0  15037-3 0  9996", "2 25544  51.6302 174.7198 0007324  96.2338 263.9486 15.49722988598233" },
	{ "SO-50", "1 27607U 02058C   26338.94303169  .00001003  00000-0  13563-3 0  9999", "2 27607  64.5525 320.5445 0066259 230.7916 128.7296 14.83382634289781" },
	{ "PO-101", "1 43678U 18084H   26339.25948186  .00002101  00000-0  16954-3 0  9997", "2 43678  98.1189 183.0023 0011252 330.4461  29.6125 15.01011202441877" },
	{ "AO-91", "1 43017U 17073E   26339.07183263  .00007280  00000-0  30019-3 0  9999", "2 43017  97.4435 202.7955 0145667  97.1336 264.6484 15.15085647491243" },
	{ "AO-123", "1 61781U 24199AY  26339.27878581  .00011946  00000-0  31959-3 0  9998", "2 61781  97.2728 206.4013 0014707  56.9299 303.3357 15.38085779160201" },
};
static int demo_satelites(uint8_t *b)   /* el blob que mandaría el ordenador */
{
	const int n = (int)(sizeof demo_tle / sizeof demo_tle[0]);
	memset(b, 0, (size_t)(16 + 176 * n)); memcpy(b, "WXTL", 4); b[4] = (uint8_t)n; b[8] = 176;
	for (int i = 0; i < n; i++) { uint8_t *r = b + 16 + 176 * i; memcpy(r, demo_tle[i][0], strlen(demo_tle[i][0])); memcpy(r + 16, demo_tle[i][1], 69); memcpy(r + 86, demo_tle[i][2], 69); }
	return 16 + 176 * n;
}
/* La identificación de un VOR: ¿suena el tono a los ms? 7 palabras por minuto, cada 10 s */
static int demo_ident(const char *id, uint32_t ms)
{
	static const char *const mo[26] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
	uint32_t p = ms % 10000 / 171;
	for (; *id; id++, p -= 2) {
		for (const char *c = mo[*id - 'A']; *c; c++) { const uint32_t d = *c == '-' ? 3 : 1; if (p < d) return 1; p -= d; if (!p--) return 0; }
		if (p < 2) return 0;
	}
	return 0;
}
