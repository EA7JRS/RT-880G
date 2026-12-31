/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Radio comercial: el panel de Operación con lo que dice el RDS de la emisora sintonizada (rds.c, de WAVE-X+). */
#include "piezas.h"
#include "rds.h"

/* Tipos de programa, los de Europa (EN 50067) */
static const char *const tipo[32] = { "", "NEWS", "AFFAIRS", "INFO", "SPORT", "EDUCATION", "DRAMA", "CULTURE", "SCIENCE", "VARIED", "POP", "ROCK", "EASY", "LIGHT CLASSIC", "CLASSICAL",
	"OTHER MUSIC", "WEATHER", "FINANCE", "CHILDREN", "SOCIAL", "RELIGION", "PHONE IN", "TRAVEL", "LEISURE", "JAZZ", "COUNTRY", "NATIONAL", "OLDIES", "FOLK", "DOCUMENTARY", "ALARM TEST", "ALARM" };
static void hex4(txt_t *o, unsigned v) { char b[5]; for (int i = 0; i < 4; i++) b[i] = "0123456789ABCDEF"[v >> (12 - 4 * i) & 15]; b[4] = 0; mas(o, b); }

/* El texto de la emisora, en dos líneas de la letra de 15; si no cabe entero, con la de 12 */
static void dicho(lienzo_t *l, int x, int y, int alto, const char *s, color_t c)
{
	const int g = parrafo(0, &letra15, 0, 0, 220, alto, 3, s, 0) <= 2;
	parrafo(l, g ? &letra15 : &letra12, x, g ? y - 3 : y, 220, g ? alto : 13, 2 + (!g && alto > 15), s, c);
}
void emisora_fm(lienzo_t *l, const vista_t *v, const tema_t *t, int y)
{
	const char *nombre = rds_name(), *dice = rds_text();
	const int pty = rds_pty(), trafico = rds_ta(), hay = rds_pi() != 0;
	uint32_t af[RDS_NAF];
	const int n_af = rds_af(af, RDS_NAF);
	int otras = 0;
	for (int i = 0; i < RDS_NON; i++) if (rds_on(i)) otras++;
	(void)v;
	caja(l, 3, y, 234, 74, 6, t->panel, trafico ? t->rojo : hay ? t->verde : t->borde);
	/* el nombre solo sale cuando han llegado sus cuatro partes */
	texto(l, &letra18, 10, y + 2, nombre[0] ? nombre : hay ? "........" : "NO RDS YET", nombre[0] ? t->texto : t->apagado);
	if (trafico) insignia(l, t, 164, y + 5, 66, "TRAFFIC NOW", t->rojo, 1);
	else {
		if (pty > 0) texto_d(l, &letra12, 230, y + 3, tipo[pty & 31], pty >= 30 ? t->rojo : t->cian);
		if (rds_tp()) texto_d(l, &letra12, 230, y + 15, "TRAFFIC INFO", t->tenue);
	}
	if (dice[0]) dicho(l, 10, y + 27, 15, dice, t->texto);
	else sec(l, 10, y + 27, 220, hay ? "No radio text" : "Waiting for the station's data", t->tenue);
	if (hay) {
		txt_t q = { "PI ", 3 }; hex4(&q, rds_pi());
		if (n_af) { mas(&q, " \xB7 "); num(&q, n_af, 1); mas(&q, " AF"); }
		if (otras) { mas(&q, " \xB7 "); num(&q, otras, 1); mas(&q, " EON"); }
		texto(l, &letra12, 10, y + 57, q.t, t->tenue);
		uint16_t todos, limpios;
		rds_counts(&todos, &limpios);
		if (todos >= 10) { txt_t c = { "", 0 }; num(&c, limpios * 100 / todos, 1); mas(&c, "% CLEAN"); texto_d(l, &letra12, 230, y + 57, c.t, limpios * 10 >= todos * 8 ? t->verde : t->ambar); }
	}
}

/* ---- la pantalla de la radio comercial ---- */
static void decimas(txt_t *o, int d) { num(o, d / 10, 1); mas(o, "."); num(o, d % 10, 1); }
void radio_fm(lienzo_t *l, const vista_t *v, const tema_t *t)
{
	const fm_radio_t *f = v->fm;
	const canal_t *c = &v->vfo->l[v->vfo->activo].c;
	const int d = (int)((c->hz + 50000u) / 100000u), trafico = rds_ta(), hay = rds_pi() != 0, pty = rds_pty();
	const uint16_t *g = v->aj->fm_mem;
	const char *nombre = rds_name(), *dice = rds_text();
	int n = 0, cual = -1;
	while (n < FM_MEMORIAS && g[n]) n++;
	for (int i = 0; i < n; i++) if (g[i] == d) cual = i;
	texto(l, &letra18, 6, 20, "FM RADIO \xB7 ANT 2", t->texto);
	{ txt_t q = { "", 0 }; color_t k = t->tenue;
	  if (f->busca) { mas(&q, "SEEKING"); k = t->ambar; } else if (f->salto) { mas(&q, "EON TRAFFIC"); k = t->ambar; } else if (cual >= 0) { mas(&q, "SAVED "); num(&q, (cual + 1) % 10, 1); k = t->verde; } else mas(&q, "87.5-108");
	  texto_d(l, &mono13, 234, 25, q.t, k); }

	if (f->lista) {         /* las guardadas, en dos columnas de cinco */
		caja(l, 3, 45, 234, 190, 6, t->panel, t->borde);
		if (!n) texto_c(l, &letra15, 120, 128, "NONE SAVED: # SAVES ONE", t->tenue);
		for (int i = 0; i < n; i++) {
			const int x = 10 + i / 5 * 114, y = 52 + i % 5 * 36, act = i == f->sel;
			txt_t q = { "", 0 }, k = { "", 0 };
			num(&k, (i + 1) % 10, 1); decimas(&q, g[i]);
			caja(l, x, y, 106, 32, 6, act ? t->tecla : t->panel, act ? t->cian : g[i] == d ? t->verde : t->borde);
			texto(l, &mono13, x + 6, y + 9, k.t, t->cian);
			texto_d(l, &mono18, x + 98, y + 6, q.t, g[i] == d ? t->verde : t->texto);
		}
		texto_c(l, &letra12, 120, 244, "UP/DOWN PICK \xB7 OK OR ITS NUMBER TUNES", t->tenue);
		texto_c(l, &letra12, 120, 258, "* DELETES \xB7 BACK CLOSES", t->tenue);
		return;
	}
	/* la emisora: nombre, lo que es y la frecuencia */
	caja(l, 3, 45, 234, 108, 6, t->panel, trafico ? t->rojo : hay ? t->verde : t->borde);
	texto_c(l, &letra18, 120, 47, nombre[0] ? nombre : hay ? "........" : "NO RDS YET", nombre[0] ? t->texto : t->apagado);
	if (trafico) insignia(l, t, 87, 71, 66, "TRAFFIC NOW", t->rojo, 1);
	else {
		txt_t q = { "", 0 };
		if (pty > 0) mas(&q, tipo[pty & 31]);
		if (rds_tp()) { if (q.n) mas(&q, " \xB7 "); mas(&q, "TRAFFIC INFO"); }
		texto_c(l, &letra15, 120, 70, q.t, pty >= 30 ? t->rojo : t->cian);
	}
	{ txt_t q = { "", 0 };
	  if (f->n_tec) { const int quiere = f->tec[0] == '1' ? 4 : 3; for (int i = 0; i < quiere; i++) { if (i == quiere - 1) mas(&q, "."); const char k[2] = { i < f->n_tec ? f->tec[i] : '-', 0 }; mas(&q, k); } }
	  else decimas(&q, d);
	  const int w = texto_ancho(&num42, q.t), x = (ANCHO - w - 34) / 2;
	  texto(l, &num42, x, 92, q.t, f->n_tec ? t->ambar : f->busca ? t->tenue : t->texto);
	  texto(l, &letra15, x + w + 6, 121, "MHz", t->tenue); }
	caja(l, 3, 156, 234, 34, 6, t->panel, t->borde);
	smetro(l, v, t, 9, 162);
	/* lo que cuenta */
	caja(l, 3, 193, 234, 58, 6, t->panel, t->borde);
	if (dice[0]) dicho(l, 10, 197, 17, dice, t->texto);
	else sec(l, 10, 197, 220, hay ? "No radio text" : "Waiting for the station's data", t->tenue);
	if (hay) {
		txt_t q = { "PI ", 3 }; hex4(&q, rds_pi());
		uint32_t af[RDS_NAF];
		const int n_af = rds_af(af, RDS_NAF);
		if (n_af) { mas(&q, " \xB7 "); num(&q, n_af, 1); mas(&q, " AF"); }
		for (int i = 0, k = 0; i < RDS_NON; i++) { const rds_on_t *o = rds_on(i); if (!o || q.n > 44) continue; char p[9]; int z = 8; for (int j = 0; j < 8; j++) p[j] = o->ps[j]; while (z && p[z - 1] == ' ') z--; p[z] = 0; mas(&q, k++ ? ", " : " \xB7 EON "); mas(&q, p); }
		sec(l, 10, 235, 180, q.t, t->tenue);
		uint16_t todos, limpios;
		rds_counts(&todos, &limpios);
		if (todos >= 10) { txt_t k = { "", 0 }; num(&k, limpios * 100 / todos, 1); mas(&k, "%"); sec_d(l, 230, 235, 40, k.t, limpios * 10 >= todos * 8 ? t->verde : t->ambar); }
	}
	texto_c(l, &letra12, 120, 256, "UP/DOWN 0.1 MHz \xB7 OK SEEK \xB7 999 OR 1011", t->tenue);
	texto_c(l, &letra12, 120, 270, "# SAVE \xB7 * SAVED \xB7 BACK STOP", t->tenue);
}
