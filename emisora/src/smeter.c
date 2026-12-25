/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "smeter.h"

smeter_t smeter_de(int dbm, uint32_t hz)
{
	smeter_t r = { 0, 0, 0, "S0" };
	const int d = dbm - (hz >= 30000000u ? -93 : -73);
	if (d >= 0) {
		const int db = d > 99 ? 99 : d;
		r.s = 9; r.mas_db = (uint8_t)db;
		r.segmentos = (uint8_t)(9 + (db > 60 ? 6 : (db + 9) / 10));
		r.texto[1] = '9';
		if (db) { char *t = r.texto + 2; *t++ = '+'; if (db >= 10) *t++ = (char)('0' + db / 10); *t++ = (char)('0' + db % 10); *t = 0; }
		return r;
	}
	const int s = 9 - (-d + 5) / 6;
	r.s = r.segmentos = (uint8_t)(s < 0 ? 0 : s);
	r.texto[1] = (char)('0' + r.s);
	return r;
}
