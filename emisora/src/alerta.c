/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "alerta.h"
#include <string.h>
static int misma(const alerta_t *a, const alerta_t *b) { return a->tipo == b->tipo && !strcmp(a->clave, b->clave); }
int alerta_pon(alertas_t *q, const alerta_t *a)
{
	for (int i = 0; i < q->n; i++) if (misma(&q->a[i], a)) {
		if (a->nivel <= q->a[i].nivel) {        /* noticias de la misma: se pone al día y no cambia de sitio */
			const uint8_t nv = q->a[i].nivel;
			q->a[i] = *a; q->a[i].nivel = nv;
			return 0;
		}
		q->n--;                                 /* ha empeorado: entra de nuevo, en su sitio */
		memmove(&q->a[i], &q->a[i + 1], sizeof q->a[0] * (unsigned)(q->n - i));
		break;
	}
	for (int i = 0; i < 6; i++) if (q->callada[i].clave[0] && q->callada[i].tipo == a->tipo && !strcmp(q->callada[i].clave, a->clave) && a->s - q->callada[i].s < ALERTA_CALLA_S && a->nivel <= q->callada[i].nivel) return 0;
	int k = 0;
	while (k < q->n && q->a[k].nivel >= a->nivel) k++;
	if (k == N_ALERTAS) return 0;
	const int cola = q->n < N_ALERTAS ? q->n : N_ALERTAS - 1;       /* llena: se cae la menos grave */
	memmove(&q->a[k + 1], &q->a[k], sizeof q->a[0] * (unsigned)(cola - k));
	q->a[k] = *a;
	if (q->n < N_ALERTAS) q->n++;
	q->suena_ms = 0; q->muda = 0;
	if (!k) q->vista_ms = 0;
	return 1;
}
void alerta_cierra(alertas_t *q, uint32_t s)
{
	if (!q->n) return;
	int v = 0;
	for (int i = 0; i < 6; i++) { if (!strcmp(q->callada[i].clave, q->a[0].clave) && q->callada[i].tipo == q->a[0].tipo) { v = i; break; } if (!q->callada[i].clave[0]) { v = i; break; } if (q->callada[i].s < q->callada[v].s) v = i; }
	memcpy(q->callada[v].clave, q->a[0].clave, sizeof q->callada[v].clave);
	q->callada[v].tipo = q->a[0].tipo; q->callada[v].nivel = q->a[0].nivel; q->callada[v].s = s;
	q->n--;
	memmove(&q->a[0], &q->a[1], sizeof q->a[0] * q->n);
	q->vista_ms = q->suena_ms = 0; q->muda = 0;
}
void alerta_tic(alertas_t *q, uint32_t ms)
{
	if (!q->n) return;
	if (ms > 10000) ms = 10000;
	q->vista_ms = (uint16_t)(q->vista_ms + ms > 60000 ? 60000 : q->vista_ms + ms);
	q->suena_ms = (uint16_t)(q->suena_ms + ms > 65000 ? 65000 : q->suena_ms + ms);
}
/* Socorro: dos tonos un segundo de cada tres, un minuto. Lo demás: dos pitidos, tres veces. */
uint16_t alerta_tono(const alertas_t *q)
{
	if (!q->n || q->muda) return 0;
	const unsigned t = q->suena_ms, f = t % 3000;
	if (q->a[0].nivel == NV_SOCORRO) return t < 60000 && f < 1000 ? (f / 250 & 1 ? 1400 : 1900) : 0;
	return t < 9000 && (f < 120 || (f >= 200 && f < 320)) ? 1050 : 0;
}
