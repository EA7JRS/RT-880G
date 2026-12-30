/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El silenciador de la emisora en el PC, con las lecturas medidas en la radio (2026-12-30) */
#include <stdio.h>
#include <string.h>
#include "../src/silen.h"

static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO línea %d: %s\n", __LINE__, #c); } } while (0)
static silen_t s;
static bool lee(int sq, int dbm, int ruido, int veces) { bool a = false; while (veces--) a = silen_lee(&s, sq, 433437500u, dbm, ruido); return a; }

int main(void)
{
	/* canal vacío sin antena (ruido 55-66) y con antena en casa (73-78): cerrado en todos los niveles */
	for (int sq = 1; sq <= 9; sq++) {
		memset(&s, 0, sizeof s);
		bool a = false;
		for (int i = 0; i < 200; i++) a |= silen_lee(&s, sq, 433437500u, -116 - i % 3, 55 + i % 12);
		V(!a);
		for (int i = 0; i < 200; i++) a |= silen_lee(&s, sq, 145500000u, -84 - i % 3, 73 + i % 6);
		V(!a);
	}
	V(silen_umbral(1) == 52 && silen_umbral(9) == 22 && silen_umbral(0) == 255);
	/* señal medida con el LBE-1420: −109 dBm ruido 28 abre del 1 al 7; −100 ruido 17 en todos; −112 ruido 43 del 1 al 3 */
	static const struct { int dbm, ruido, abre_hasta; } m[] = { { -112, 43, 3 }, { -109, 28, 7 }, { -105, 22, 8 }, { -100, 17, 9 }, { -94, 15, 9 } };
	for (unsigned k = 0; k < sizeof m / sizeof m[0]; k++)
		for (int sq = 1; sq <= 9; sq++) {
			memset(&s, 0, sizeof s);
			lee(sq, -116, 60, 50);                  /* aprende el canal vacío */
			V(lee(sq, m[k].dbm, m[k].ruido, 3) == (sq <= m[k].abre_hasta));
		}
	/* Squelch 0: siempre abierto */
	memset(&s, 0, sizeof s); V(lee(0, -118, 66, 10));
	/* una estación débil que se va un momento: la cola la aguanta 240 ms y luego cierra */
	memset(&s, 0, sizeof s); lee(4, -116, 60, 50);
	V(lee(4, -109, 28, 5));
	V(lee(4, -112, 50, 5));                 /* 100 ms con ruido: sigue */
	V(!lee(4, -116, 60, 10));               /* 300 ms: ya cerró */
	/* una portadora fuerte que se va: cierra en la primera lectura, sin cola */
	memset(&s, 0, sizeof s); lee(4, -116, 60, 50);
	V(lee(4, -80, 8, 20));
	V(!lee(4, -115, 60, 1));
	/* la señal clara mantiene abierto aunque el ruido salte (multitrayecto) */
	memset(&s, 0, sizeof s); lee(4, -116, 60, 50);
	V(lee(4, -95, 15, 10));
	V(lee(4, -96, 50, 30));                 /* 600 ms de ruido alto con −96 dBm: abierto */
	/* el suelo aprendido sube despacio si el canal se queda vacío más alto */
	memset(&s, 0, sizeof s); lee(1, -118, 60, 1); lee(1, -110, 60, 200);
	V(silen_suelo(&s, 433437500u) == -116);   /* 200 lecturas = 4 s: +2 dB */
	printf("silenciador: %d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
