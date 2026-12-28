/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "carga.h"
#include <string.h>

int carga_parte(const flash_t *f, carga_t *c, int sector, int p, const uint8_t *b)
{
	const uint32_t d = c->dir + GU_SECTOR * (uint32_t)sector + 1024u * (uint32_t)p;
	if (sector < 0 || d >= c->fin || p < 0 || p > 3) return 0;
	const uint32_t cr = guarda_crc(0, b, 1024);
	if (c->sector == sector + 1 && c->p == p && c->crc == cr) return 1;     /* otra vez la misma: se perdió nuestra respuesta */
	const int sigue = p ? c->sector == sector + 1 && c->p == p - 1 : sector || c->cabecera(b);
	c->sector = 0; c->olvida();
	if (!sigue || (!p && !f->borra(d))) return 0;
	for (uint32_t i = 0; i < 1024; i += 256) {
		const uint32_t q = !sector && !p && !i ? CARGA_CAB : 0;          /* la cabecera, lo último de todo */
		if (q) memcpy(c->cab, b, CARGA_CAB);
		if (!f->escribe(d + i + q, b + i + q, 256u - q)) return 0;
	}
	if (!sector && p == 3 && (!f->escribe(c->dir, c->cab, CARGA_CAB) || !c->inicio(f))) return 0;
	c->sector = (uint8_t)(sector + 1); c->p = (uint8_t)p; c->crc = cr;
	return 1;
}
