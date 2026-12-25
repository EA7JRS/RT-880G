/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "editor.h"
#include <string.h>

static const char *const letras[10] = { " 0", ".,?!-/:@+1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
const char *editor_letras(int c) { return c >= 0 && c < 10 ? letras[c] : ""; }

void editor_inicio(editor_t *e, int max, const char *x)
{
	memset(e, 0, sizeof *e);
	e->max = (uint8_t)(max < 1 ? 1 : max > (int)sizeof e->t - 1 ? (int)sizeof e->t - 1 : max);
	while (x[e->n] && e->n < e->max) { e->t[e->n] = x[e->n]; e->n++; }
}
void editor_tic(editor_t *e, uint32_t ms)
{
	if (!e->ultima) return;
	if (ms >= 1000u || e->ms + ms >= 1000u) e->ultima = 0; else e->ms = (uint16_t)(e->ms + ms);
}
void editor_tecla(editor_t *e, char k)
{
	if (k == '*') { e->modo = (uint8_t)((e->modo + 1) % N_ED); e->ultima = 0; return; }
	if (k == '<') { if (e->n) e->t[--e->n] = 0; e->ultima = 0; return; }
	if (k < '0' || k > '9') return;
	const char *l = letras[k - '0'];
	int sigue = k == e->ultima && e->n && e->modo != ED_CIFRAS;
	if (!sigue && e->n >= e->max) return;
	e->vuelta = (uint8_t)(sigue ? (e->vuelta + 1u) % strlen(l) : 0u);
	char c = e->modo == ED_CIFRAS ? k : l[e->vuelta];
	if (e->modo == ED_MINUS && c >= 'A' && c <= 'Z') c = (char)(c + 32);
	if (!sigue) e->t[++e->n] = 0;
	e->t[e->n - 1] = c;
	e->ultima = e->modo == ED_CIFRAS ? 0 : k; e->ms = 0;
}
