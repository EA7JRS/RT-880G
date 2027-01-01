/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* AM, banda lateral y telegrafía en el PC: oscilador y filtro de cada modo, y el control de ganancia y el silenciador
 * contra un receptor simulado (0x67 = señal en la antena más la ganancia del escalón) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/lineal.h"

static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)

static lineal_rx_t r;
static int dbm, bruto_max;
/* una lectura con la señal a s dBm: lo que marca el chip con esa ganancia, entre su suelo y su techo */
static bool lee(bool ssb, int sql, int s, int ruido, int veces)
{
	bool a = false;
	while (veces--) {
		int b = 2 * (s + lineal_db(r.i) + 7 + 160);
		b = b < 40 ? 40 : b > 400 ? 400 : b;
		bruto_max = b;
		a = lineal_lee(&r, ssb, sql, (unsigned)b, ruido, &dbm);
	}
	return a;
}

int main(void)
{
	ajustes_t a; memset(&a, 0, sizeof a);
	a.son.cw_tono = 8; a.son.ssb = 4;               /* de fábrica: 700 Hz y 3 kHz */
	lineal_t l;
	V(!lineal_de(M_FM, 145500000, &a, &l) && !lineal_de(M_APRS, 144800000, &a, &l) && !lineal_de(M_WFM, 98000000, &a, &l));
	V(lineal_de(M_AM, 121500000, &a, &l) && l.lo_hz == 121500000 && l.r47 == 0x6740 && !l.fi_cero && l.r43 == 0x3048);
	V(!l.de_fabrica);
	/* canales de 8,33 kHz: el número no es la frecuencia, y el filtro es el estrecho */
	V(lineal_de(M_AM, 118005000, &a, &l) && l.lo_hz == 118000000 && l.r43 == 0x2058);
	V(lineal_de(M_AM, 132010000, &a, &l) && l.lo_hz == 132008333 && l.r43 == 0x2058 && lineal_de(M_AM, 136990000, &a, &l) && l.lo_hz == 136991667);
	V(lineal_de(M_AM, 125650000, &a, &l) && l.lo_hz == 125650000 && l.r43 == 0x3048 && lineal_de(M_AM, 113005000, &a, &l) && l.lo_hz == 113005000);
	a.son.am_aire = 1; V(lineal_de(M_AM, 121500000, &a, &l) && l.r43 == 0x2058 && !l.de_fabrica);
	a.son.am_aire = 2; V(lineal_de(M_AM, 121500000, &a, &l) && l.r43 == 0x3028 && l.r47 == 0x6740 && !l.fi_cero && l.de_fabrica);    /* como la 1.16 */
	V(lineal_de(M_USB, 144300000, &a, &l) && !l.de_fabrica && l.r43 == 0x2048);        /* solo la AM */
	a.son.am_aire = 3; V(lineal_de(M_AM, 121500000, &a, &l) && !l.de_fabrica && l.r43 == 0x3048);       /* un valor de más (hubo una opción Test): como Wide */
	a.son.am_aire = 0;
	V(lineal_de(M_USB, 144300000, &a, &l) && l.lo_hz == 144300000 + LINEAL_BFO && l.r47 == 0x6540 && l.fi_cero && l.r43 == 0x2048);
	V(lineal_de(M_LSB, 28500000, &a, &l) && l.lo_hz == 28500000 - LINEAL_BFO);
	V(lineal_de(M_CW, 144050000, &a, &l) && l.lo_hz == 144049300 && l.r43 == 0x0048);
	a.son.cw_desp = 2; V(lineal_de(M_CW, 144050000, &a, &l) && l.lo_hz == 144049200);
	a.son.cw_desp = -6; a.son.cw_tono = 0; V(lineal_de(M_CW, 144050000, &a, &l) && l.lo_hz == 144050000);
	/* la tabla: de menos a más ganancia, sin repetir palabra */
	for (int i = 1; i < lineal_pasos; i++) V(lineal_db(i) > lineal_db(i - 1) && lineal_palabra(i) != lineal_palabra(i - 1));
	/* los dB de cada escalón, los de sus cuatro etapas; escalones de 5 dB como mucho; y con señal floja, el LNA corto entero */
	for (int i = 0; i < lineal_pasos; i++) {
		static const int corto[4] = { -33, -30, -24, 0 }, lna[8] = { -24, -19, -14, -9, -6, -4, -2, 0 }, mez[4] = { -8, -6, -3, 0 }, pga[8] = { -33, -27, -21, -15, -9, -6, -3, 0 };
		const unsigned w = lineal_palabra(i);
		V(w < 0x400 && lineal_db(i) == corto[w >> 8] + lna[w >> 5 & 7] + mez[w >> 3 & 3] + pga[w & 7]);
		V((lineal_db(i) < -30) == (w >> 8 != 3));
		if (i) V(lineal_db(i) - lineal_db(i - 1) <= 5);
	}
	V(lineal_palabra(lineal_pasos - 1) == 0x3FF && lineal_db(-5) == lineal_db(0) && lineal_db(999) == 0);

	/* la ganancia baja con señal fuerte hasta dejarla en su sitio, y el nivel que se enseña no cambia con ella */
	for (int s = -120; s <= -10; s += 5) {
		lineal_empieza(&r); lee(false, 0, s, 20, 400);
		V(abs(dbm - s) <= 1 || s < -140);
		V(bruto_max <= 142 + 6);                /* sin saturar */
		if (s <= -100) V(r.i == lineal_pasos - 1);
	}
	/* recién sintonizado, 160 ms callado aunque haya señal o el silenciador esté abierto */
	lineal_empieza(&r); V(!lee(false, 0, -60, 10, 8) && lee(false, 0, -60, 10, 1));
	lineal_empieza(&r); V(!lee(true, 0, -60, 10, 8) && lee(true, 0, -60, 10, 1));

	/* AM: canal vacío cerrado de 1 a 9 (ruido 73-78 con antena, 60-66 sin ella); una portadora abre; al irse, cierra */
	for (int sql = 1; sql <= 9; sql++) {
		lineal_empieza(&r); bool ab = false;
		for (int i = 0; i < 300; i++) ab |= lee(false, sql, -90 - i % 3, 73 + i % 6, 1);
		for (int i = 0; i < 300; i++) ab |= lee(false, sql, -118 - i % 3, 60 + i % 7, 1);
		V(!ab);
		V(lee(false, sql, -70, 12, 20));
		V(!lee(false, sql, -110, 65, 40) && r.i == lineal_pasos - 1);   /* ganancia entera otra vez */
		V(lee(false, sql, -70, 12, 20) && !lee(false, sql, -84, 75, 60));       /* y con el vacío alto de una antena en casa también cierra */
	}
	/* una portadora floja: con ruido 45 abre al nivel 4 (la FM pide 41), y no al 9 */
	lineal_empieza(&r); V(lee(false, 4, -100, 45, 20)); lineal_empieza(&r); V(!lee(false, 9, -100, 45, 20));
	/* un desvanecimiento de 200 ms no corta */
	lineal_empieza(&r); V(lee(false, 4, -80, 15, 30) && lee(false, 4, -95, 72, 10) && lee(false, 4, -80, 15, 1));

	/* banda lateral: aprende el canal vacío (con antena −84 dBm: un umbral fijo no valdría) y abre con voz por encima */
	for (int vacio = -118; vacio <= -84; vacio += 17) for (int sql = 1; sql <= 9; sql += 4) {
		lineal_empieza(&r); lee(true, sql, vacio, 75, 200);
		bool ab = false;
		for (int i = 0; i < 300; i++) ab |= lee(true, sql, vacio + i % 3, 75, 1);
		V(!ab);
		V(lee(true, sql, vacio + 20, 40, 5));
		V(lee(true, sql, vacio, 75, 40));       /* 0,8 s de pausa: sigue abierto */
		V(!lee(true, sql, vacio, 75, 15));      /* más de 1 s: cierra */
	}
	/* en una pausa corta la ganancia no sube: el ruido no «respira» */
	lineal_empieza(&r); lee(true, 0, -50, 20, 200); { const int g = r.i; lee(true, 0, -110, 75, 70); V(r.i == g); lee(true, 0, -110, 75, 400); V(r.i > g); }
	/* lecturas al azar: nunca fuera de la tabla */
	srand(880); lineal_empieza(&r);
	for (int i = 0; i < 200000; i++) { lineal_lee(&r, i >> 12 & 1, rand() % 12 - 1, (unsigned)rand(), rand() % 128, &dbm); if (r.i < 0 || r.i >= lineal_pasos) { V(0); break; } }
	printf("AM, banda lateral y telegrafía: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
