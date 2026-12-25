/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "trama.h"
#include <string.h>
#include "ax25.h"

int trama_arma(const char *indicativo, int ssid, const char *ruta, const char *destino, const char *info, int n, uint8_t *f, int max)
{
	if (!indicativo[0] || n <= 0 || max < 10 * 7 + 2 + n) return 0;
	int k = 0, ultima = 7;
	ax25_put_addr(f, destino, 0, 0, 0); k += 7;
	ax25_put_addr(f + k, indicativo, ssid & 15, 0, 0); k += 7;
	const char *s = ruta;
	for (int i = 0; *s && i < 8; i++) {
		int l = 0, ss = 0;
		char call[10];
		while (s[l] && s[l] != ',') l++;
		if (!ax25_parse_call(s, l, call, &ss)) return 0;
		ax25_put_addr(f + k, call, ss, 0, 0);
		ultima = k; k += 7;
		s += l;
		if (*s == ',') s++;
	}
	if (*s) return 0;
	f[ultima + 6] |= 1;             /* fin de las direcciones */
	f[k++] = 0x03; f[k++] = 0xF0;
	memcpy(f + k, info, (size_t)n);
	ax25_normalize(f, k + n);
	return k + n;
}
void trama_mio(const char *indicativo, int ssid, char o[10])
{
	int n = 0;
	while (n < 6 && indicativo[n]) { o[n] = indicativo[n]; n++; }
	ssid &= 15;
	if (n && ssid) { o[n++] = '-'; if (ssid > 9) o[n++] = '1'; o[n++] = (char)('0' + ssid % 10); }
	o[n] = 0;
}
