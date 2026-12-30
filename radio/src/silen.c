/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El silenciador de FM (silen.h). Como el de WAVE-X+:
 * - abre cuando la lectura de ruido del chip baja del umbral del nivel, y una vez abierto se queda mientras no pase
 *   del umbral más 6;
 * - una señal clara sobre el canal vacío de esa frecuencia (aprendido con el silenciador cerrado) lo mantiene abierto
 *   aunque el ruido suba un momento (multitrayecto, la radio inclinada): solo mantiene, no abre;
 * - con el ruido por encima, aún 240 ms de cola, para que una estación débil no corte a golpes;
 * - pero si era una portadora fuerte y su nivel ha caído al del canal vacío, se ha ido: cierra sin cola (sin el
 *   golpe de ruido al soltar el otro la PTT).
 * Umbrales de la RT-880G (2026-12-30, 433,4375 MHz, sin antena, LBE-1420 en una carga): canal vacío ruido 55-66;
 * señal −112 dBm ruido 43, −109 ruido 27-30, −105 ruido 22, −100 ruido 16-19, más de −96 ruido 14-17. Con antena en
 * casa, vacío ruido 73-78. Nivel 1: ruido < 52 (abre hacia −113 dBm); 9: < 22 (hacia −105). En WAVE-X+ (DM-32), 43 a 19 */
#include "silen.h"

int silen_umbral(int sq) { return sq <= 0 ? 255 : 52 - (15 * ((sq > 9 ? 9 : sq) - 1)) / 4; }
static int tramo(uint32_t hz) { uint32_t t = hz / 10000000u; return (int)(t > 65u ? 65u : t); }
int silen_suelo(const silen_t *s, uint32_t hz) { return s->suelo[tramo(hz)]; }

bool silen_lee(silen_t *s, int sq, uint32_t hz, int dbm, int ruido)
{
	if (sq < 0) sq = 0;
	if (sq > 9) sq = 9;
	const int t = tramo(hz);
	if (!s->abierto) {                          /* el canal vacío: el más bajo, que sube 1 dB cada 2 s sin nada más bajo */
		if (!s->suelo[t] || dbm < s->suelo[t]) { s->suelo[t] = (int16_t)dbm; s->suelo_t = 0; }
		else if (++s->suelo_t >= 2000 / SILEN_MS) { s->suelo_t = 0; if (s->suelo[t] < -40) s->suelo[t]++; }
	}
	const int umbral = silen_umbral(sq), q0 = s->suelo[t];
	bool quiere = sq == 0 || (s->abierto ? ruido < umbral + 6 : ruido < umbral);
	if (sq && s->abierto && q0 && dbm >= q0 + 6 + 2 * sq) quiere = true;      /* una señal clara mantiene */
	if (quiere || !s->abierto) s->cola_ms = 0;
	else if ((s->cola_ms += SILEN_MS) < 240) quiere = true;                /* la cola */
	if (sq && s->abierto && q0 && ruido >= umbral &&
	    ((s->pico >= q0 + 12 && dbm <= q0 + 4) || (s->pico >= q0 + 24 && dbm <= s->pico - 20 && dbm <= q0 + 16 && ruido >= umbral + 6))) {
		quiere = false; s->cola_ms = 240;    /* la portadora se ha ido */
	}
	s->pico = (int16_t)(s->abierto && dbm < s->pico - 3 ? s->pico - 3 : dbm);
	s->abierto = quiere;
	return quiere;
}
