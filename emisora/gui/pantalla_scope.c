/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* SCOPE: espectro, escala, cascada y marca. Los datos y sus reglas, en src/barrido.c. */
#include "piezas.h"
#include "smeter.h"

#define GX 27           /* dos puntos de pantalla por punto medido: 202 de ancho */
#define GY 49
#define GH 84
#define AY 159          /* cascada */

static int alto(const barrido_t *b, int dbm)   /* puntos desde la base */
{
	const int base = b->fija ? -130 : b->ruido - 5, rango = b->fija ? 90 : BAR_VENTANA;
	const int h = (dbm - base) * GH / rango;
	return h < 0 ? 0 : h > GH ? GH : h;
}
static color_t tono(const tema_t *t, int v)     /* 0 a 15: azul, cian, verde, amarillo y rojo; de noche, solo rojos */
{
	const int k = v * 17;
	if (t->noche) return (color_t)((k * 31 / 255) << 11);
	if (k < 64) return RGB((uint32_t)(40 + k * 2));
	if (k < 128) return RGB((uint32_t)(((k - 64) * 4) << 8 | 168));
	if (k < 192) return RGB((uint32_t)(((k - 128) * 4) << 16 | 255 << 8 | (168 - (k - 128) * 2)));
	return RGB((uint32_t)(255 << 16 | (255 - (k - 192) * 4) << 8 | 40));
}
static void punteada(lienzo_t *l, int x, int y, int h, color_t c) { for (int j = y; j < y + h; j += 3) rect(l, x, j, 2, 1, c); }

void scope_pant(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const barrido_t *b = v->bar;
	const int y0 = l->y0, y1 = l->y0 + FRANJA;
	char f[12];
	txt_t q = { "", 0 };
	texto(l, &letra18, 6, 20, "SCOPE", t->texto);
	mas(&q, "+/-"); mas(&q, bar_nombre[b->vano]);
	texto_d(l, &mono13, 234, 25, q.t, t->cian);

	/* espectro */
	caja(l, 3, 45, 234, 97, 6, t->panel, t->borde);
	if (y1 > GY - 2 && y0 < GY + GH + 6) {
		static const int8_t s_dbm[5] = { -117, -105, -93, -73, -53 };
		static const char *const s_txt[5] = { "5", "7", "9", "+20", "+40" };
		for (int k = 0; k < 5; k++) {                   /* unidades S, las de VHF */
			const int y = GY + GH - alto(b, s_dbm[k]);
			if (y <= GY + 5 || y >= GY + GH - 2) continue;
			for (int x = GX; x < GX + BAR_N * 2; x += 4) rect(l, x, y, 1, 1, t->borde);
			texto_d(l, &letra12, GX - 3, y - 8, s_txt[k], k == 2 ? t->ambar : t->tenue);
		}
		for (int i = 0; i < BAR_N && b->hay; i++) {
			const int d = barrido_dbm(b, i), x = GX + i * 2;
			if (d > -200) {
				const int h = alto(b, d);
				const color_t c = d >= -73 ? t->rojo : d >= -93 ? t->ambar : d >= b->ruido + 10 ? t->verde : t->apagado;
				rect(l, x, GY + GH - h, 2, h ? h : 1, c);
			}
			if (b->pico[i] && b->pico[i] - 200 > d + 2) rect(l, x, GY + GH - alto(b, b->pico[i] - 200), 2, 1, b->max ? t->cian : t->texto);
			if (b->canal[i]) rect(l, x, GY, 2, 4, t->verde);        /* una memoria cae aquí */
		}
		if (b->hay) { const int y = GY + GH - alto(b, b->ruido); for (int x = GX; x < GX + BAR_N * 2; x += 6) rect(l, x, y, 3, 1, t->tenue); }
		if (b->ref >= 0) punteada(l, GX + b->ref * 2, GY, GH, t->cian);
		punteada(l, GX + b->marca * 2, GY, GH, t->ambar);
		for (int k = 0; k < 5; k++) rect(l, GX + k * 50, GY + GH + 1, 1, k == 2 ? 5 : 3, t->tenue);
	}
	vfo_texto(barrido_hz(b, 0), f); texto(l, &letra12, 5, 143, f, t->tenue);
	vfo_texto(b->centro, f); texto_c(l, &letra12, GX + BAR_N, 143, f, t->cian);
	vfo_texto(barrido_hz(b, BAR_N - 1), f); texto_d(l, &letra12, 235, 143, f, t->tenue);

	/* cascada: lo más nuevo, arriba */
	rect(l, GX - 2, AY - 2, BAR_N * 2 + 4, BAR_FILAS + 4, t->panel);
	for (int y = y0 > AY ? y0 : AY; y < y1 && y < AY + b->n_agua; y++) {
		color_t *p = l->px + (y - y0) * ANCHO + GX;
		for (int i = 0; i < BAR_N; i++) { const color_t c = tono(t, barrido_tono(b, y - AY, i)); *p++ = c; *p++ = c; }
	}
	if (b->ref >= 0) rect(l, GX + b->ref * 2, AY + BAR_FILAS + 3, 2, 4, t->cian);
	rect(l, GX + b->marca * 2 - 1, AY + BAR_FILAS + 3, 4, 4, t->ambar);

	/* la marca */
	const uint32_t hz = barrido_hz(b, b->marca);
	const int d = b->oye ? v->dbm : barrido_dbm(b, b->marca);
	const int mem = b->canal[b->marca];
	vfo_texto(hz, f);
	texto(l, &mono18, 6, 224, f, b->oye ? t->verde : t->texto);
	q.n = 0; q.t[0] = 0;
	if (d > -200) { const smeter_t s = smeter_de(d, hz); mas(&q, s.texto); mas(&q, "  "); num(&q, d, 1); mas(&q, " dBm"); } else mas(&q, "...");
	texto_d(l, &letra15, 234, 226, q.t, d >= b->ruido + 10 ? t->ambar : t->tenue);
	q.n = 0; q.t[0] = 0;
	color_t c = t->tenue;
	if (b->ref >= 0 && b->hay) {
		const int32_t df = ((int32_t)b->marca - b->ref) * (int32_t)(bar_paso[b->vano] / 100);    /* en décimas de kHz */
		const int dd = barrido_dbm(b, b->marca) - barrido_dbm(b, b->ref);
		mas(&q, "dF "); mas(&q, df < 0 ? "-" : "+"); deci(&q, df < 0 ? -df : df, 1); mas(&q, " kHz   dB "); mas(&q, dd < 0 ? "-" : "+"); num(&q, dd < 0 ? -dd : dd, 1);
		c = t->cian;
	} else {
		mas(&q, b->oye ? "LISTENING" : b->pausa ? "PAUSED" : "SWEEP ");
		if (!b->oye && !b->pausa) num(&q, b->pasadas, 1);
		if (b->max) mas(&q, "  MAX");
		if (b->fija) mas(&q, "  FIXED");
		c = b->oye ? t->verde : b->pausa ? t->ambar : t->tenue;
	}
	texto(l, &letra12, 6, 245, q.t, c);
	if (mem && mem <= v->vfo->n_mem) texto_d(l, &letra12, 234, 245, v->vfo->mem[mem - 1].nombre, t->verde);
	texto_c(l, &letra12, 120, 259, "1/3 SPAN \xB7 2 LISTEN \xB7 4/6 SIGNAL \xB7 5 CENTRE", t->tenue);
	texto_c(l, &letra12, 120, 272, "7 REF \xB7 8 MAX \xB7 9 SCALE \xB7 0 PAUSE \xB7 OK VFO", t->tenue);
}
