/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "oidas.h"
#include <string.h>

void oidas_nombre(const uint8_t *f, char o[10])
{
	int n = 0;
	for (int i = 0; i < 6; i++) { const char c = (char)(f[i] >> 1); if (c > ' ' && c < 127) o[n++] = c; }
	const int s = f[6] >> 1 & 15;
	if (s) { o[n++] = '-'; if (s > 9) o[n++] = '1'; o[n++] = (char)('0' + s % 10); }
	o[n] = 0;
}
bool oidas_lee(oida_t *o, const uint8_t *f, int len)
{
	memset(o, 0, sizeof *o);
	o->metros = -1; o->len = (uint16_t)len;
	if (len < 15) return false;
	memcpy(o->de, f + 7, 7);
	for (int k = 14; !(f[k - 1] & 1) && k + 7 <= len && k < 14 + 8 * 7; k += 7) if (f[k + 6] & 0x80) memcpy(o->via, f + k, 7);
	char de[10];
	oidas_nombre(o->de, de);
	return de[0] != 0;
}
bool oidas_mete(oidas_t *q, const oida_t *o)
{
	if (q->n >= OIDAS_N) return false;
	q->o[q->n++] = *o;
	return true;
}
bool oidas_saca(oidas_t *q, uint32_t ms, bool ya, oida_t *o)
{
	if (!q->n || (!ya && (uint16_t)(ms - q->o[0].ms) < OIDAS_TARDE_MS)) return false;
	*o = q->o[0];
	memmove(&q->o[0], &q->o[1], sizeof q->o[0] * (size_t)--q->n);
	return true;
}
