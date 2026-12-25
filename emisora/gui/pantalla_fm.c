/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Radio comercial: el panel de Operación con lo que dice el RDS de la emisora sintonizada (rds.c, de WAVE-X+). */
#include "piezas.h"
#include "rds.h"

/* Tipos de programa, los de Europa (EN 50067) */
static const char *const tipo[32] = { "", "NEWS", "AFFAIRS", "INFO", "SPORT", "EDUCATION", "DRAMA", "CULTURE", "SCIENCE", "VARIED", "POP", "ROCK", "EASY", "LIGHT CLASSIC", "CLASSICAL",
	"OTHER MUSIC", "WEATHER", "FINANCE", "CHILDREN", "SOCIAL", "RELIGION", "PHONE IN", "TRAVEL", "LEISURE", "JAZZ", "COUNTRY", "NATIONAL", "OLDIES", "FOLK", "DOCUMENTARY", "ALARM TEST", "ALARM" };
static void hex4(txt_t *o, unsigned v) { char b[5]; for (int i = 0; i < 4; i++) b[i] = "0123456789ABCDEF"[v >> (12 - 4 * i) & 15]; b[4] = 0; mas(o, b); }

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
	if (dice[0]) parrafo(l, &letra12, 10, y + 27, 220, 13, 2, dice, t->texto);
	else texto(l, &letra12, 10, y + 27, hay ? "No radio text" : "Waiting for the station's data", t->tenue);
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
