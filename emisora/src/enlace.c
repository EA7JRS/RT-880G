/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "enlace.h"
#include <string.h>
#include "faros.h"
#include "simb.h"
#include "satelites.h"

#define TOPE (16 + 176 * MAXSATS)       /* lo más largo que llega: los satélites */
static const enlace_placa_t *pl;
static nor_estado_t aj;
static uint8_t tr[6 + TOPE];
static int n;
static uint32_t quieto, sin_cargar;
static const char *que;

void enlace_inicio(const enlace_placa_t *p, nor_estado_t ajustes) { pl = p; aj = ajustes; n = 0; que = 0; }
static void responde(uint8_t orden, const uint8_t *p, int k)
{
	uint8_t o[6 + 48] = { 0xAB, 0xCD, (uint8_t)(orden | 0x80u), (uint8_t)k, 0 };
	uint8_t s = (uint8_t)(o[2] + o[3]);
	for (int i = 0; i < k; i++) { o[5 + i] = p[i]; s = (uint8_t)(s + p[i]); }
	o[5 + k] = s;
	pl->envia(o, k + 6);
}
static void uno(uint8_t orden, enl_t e) { const uint8_t b = (uint8_t)e; responde(orden, &b, 1); }
static void pon32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> 8 * i); }
static void trama(uint8_t orden, const uint8_t *p, int k)
{
	if (orden == 'I' && !k) {
		uint8_t b[48] = { 0 };
		for (int i = 0; i < 23 && pl->version[i]; i++) b[i] = (uint8_t)pl->version[i];
		const int v = faros_cuantos();
		b[24] = 1; b[25] = (uint8_t)aj; b[26] = (uint8_t)nor_datos(0); b[27] = (uint8_t)nsats; b[28] = (uint8_t)v; b[29] = (uint8_t)(v >> 8);
		const int sb = simb_cuantos(); b[30] = (uint8_t)sb; b[31] = (uint8_t)(sb >> 8);
		pon32(b + 32, faros_fecha()); pon32(b + 36, faros_crc()); pon32(b + 40, nor_id()); pon32(b + 44, simb_crc());
		responde(orden, b, (int)sizeof b);
	} else if ((orden == 'v' || orden == 's') && k == 3 + 1024) {
		if (!pl->bateria()) { uno(orden, ENL_BATERIA); return; }
		const nor_estado_t e = nor_datos(1);
		const int sec = p[0] | p[1] << 8;
		que = orden == 'v' ? "LOADING VOR" : "LOADING SYMBOLS"; sin_cargar = 0;
		uno(orden, e == NOR_AJENA ? ENL_AJENA : e == NOR_BIEN && (orden == 'v' ? faros_parte(&nor, sec, p[2], p + 3) : simb_parte(&nor, sec, p[2], p + 3)) ? ENL_BIEN : ENL_MAL);
	} else if (orden == 'u' && k > 0) {
		if (!pl->bateria()) { uno(orden, ENL_BATERIA); return; }
		que = "LOADING SATELLITES"; sin_cargar = 0;
		uno(orden, aj == NOR_AJENA ? ENL_AJENA : aj == NOR_BIEN && satelites_guarda(&nor, p, k) ? ENL_BIEN : ENL_MAL);
	}
}
void enlace_byte(uint8_t c)
{
	quieto = 0;
	if (!n && c != 0xAB) return;
	if (n == 1 && c != 0xCD) { n = c == 0xAB; return; }
	if (n == 2 && c != 'I' && c != 'v' && c != 's' && c != 'u') { n = c == 0xAB; return; }      /* nuestra propia respuesta, si el cable la devuelve */
	tr[n++] = c;
	if (n < 6) { if (n == 5 && (tr[3] | tr[4] << 8) > TOPE) n = 0; return; }
	const int k = tr[3] | tr[4] << 8;
	if (n < 6 + k) return;
	uint8_t s = 0;
	for (int i = 2; i < 5 + k; i++) s = (uint8_t)(s + tr[i]);
	n = 0;
	if (s == tr[5 + k]) trama(tr[2], tr + 5, k);
}
void enlace_tic(uint32_t ms)
{
	quieto += ms;
	if (quieto >= 300) { n = 0; quieto = 300; }
	sin_cargar += ms;
	if (sin_cargar >= 2000) { que = 0; sin_cargar = 2000; }
}
const char *enlace_nota(void) { return que; }
