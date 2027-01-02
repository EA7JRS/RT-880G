/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Pruebas de acars.c: bloques hechos aquí (MSK de 2400 Bd a 12 kHz), limpios, con ruido, al revés, con el reloj desviado y
 * con letras tocadas. Con ACARS_GRAB=fichero.raw (s16le, mono, 12 kHz) lee además una grabación: no van al repositorio. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "acars.h"
#include "acars_mod.h"
static int fails, n;
static void V(const char *q, int ok) { n++; if (!ok) { printf("FALLO %s\n", q); fails++; } }
static int oye(int ns, acars_t *m) { acars_inicio(); int k = 0; for (int i = 0; i < ns; i += 64) { acars_muestras(pcm + i, ns - i < 64 ? ns - i : 64); k += acars_saca(m); } return k; }
int main(void)
{
	static const char avion[] = "2.EC-MLP\x15H12", txt[] = "M01AIB3952#M1BPOSN3631W00617,,104215,350,,,M54,27045,142\r\n/END", tierra[] = "2.EC-MLP\x15_dS";
	uint8_t b[300]; acars_t m;
	int k = bloque(avion, txt, 3, b);
	V("se lee el bloque", acars_lee(b, k, &m) && !strcmp(m.matricula, "EC-MLP") && !strcmp(m.etiqueta, "H1") && m.bloque == '2' && !m.de_tierra && !strcmp(m.vuelo, "IB3952") && !strcmp(m.numero, "M01A") && !strncmp(m.texto, "#M1BPOSN3631W00617", 18) && strstr(m.texto, "\n/END") && !m.sigue && !m.arreglados);
	for (int caso = 0; caso < 6; caso++) {
		static const struct { const char *q; double s, p; int g; } c[6] = { { "limpio", 0, 0, 1 }, { "ruido 0,35", 0.35, 0, 1 }, { "al revés", 0.1, 0, -1 }, { "un 0,15 % rápido", 0.1, 1500, 1 }, { "un 0,15 % lento", 0.1, -1500, 1 }, { "nada más que tono antes", 0.01, 300, 1 } };
		V(c[caso].q, oye(modula(b, k, c[caso].s, c[caso].p, c[caso].g), &m) == 1 && !strcmp(m.vuelo, "IB3952"));
	}
	uint8_t t[32]; const int kt = bloque(tierra, 0, 3, t);
	V("acuse de tierra, sin texto", oye(modula(t, kt, 0.1, 0, 1), &m) == 1 && m.de_tierra && !m.n && !strcmp(acars_que(m.etiqueta), "ACK"));
	int ruido = 0; for (int i = 0; i < 30; i++) ruido += oye(modula(b, k, 0.5, 0, 1), &m);
	printf("con ruido 0,5 (3 dB en 6 kHz): %d de 30\n", ruido); V("con ruido 0,5, al menos 24 de 30", ruido >= 24);
	int seguidos = 0; acars_inicio(); for (int i = 0; i < 200; i++) { const int de = i * 37 % 1500, ns = modula(b, k, 0.35, (i % 7 - 3) * 500, i & 1 ? 1 : -1); for (int j = de; j < ns; j += 64) { acars_muestras(pcm + j, ns - j < 64 ? ns - j : 64); seguidos += acars_saca(&m); } }
	printf("seguidos, con ruido 0,35 y el reloj hasta un 0,15 %% fuera: %d de 200\n", seguidos); V("seguidos, todos menos dos como mucho", seguidos >= 198);
	int bien = 0, mal = 0;
	for (int i = 0; i < 2000; i++) {        /* una o dos letras con un bit tocado */
		uint8_t e[300]; memcpy(e, b, (size_t)k); const int q = 1 + i % 2;
		for (int j = 0; j < q; j++) { rnd = rnd * 1103515245u + 12345u; e[(rnd >> 8) % (unsigned)(k - 2) ] ^= (uint8_t)(1 << (rnd >> 24) % 8); }
		if (acars_lee(e, k, &m)) { if (!strcmp(m.vuelo, "IB3952") && !strncmp(m.texto, "#M1BPOSN3631W00617,,104215,350,,,M54,27045,142\n/END", 52)) bien++; else mal++; }
	}
	printf("con 1 o 2 letras tocadas: %d de 2000 arregladas, %d mal\n", bien, mal); V("se arreglan casi todas", bien > 1950 && mal <= 3);
	for (int i = 0; i < 200000; i++) { uint8_t e[300]; const int l = (int)(rnd % 300); for (int j = 0; j < l; j++) { rnd = rnd * 1103515245u + 12345u; e[j] = (uint8_t)(rnd >> 16); } (void)acars_lee(e, l, &m); }
	for (int i = 0; i < 400000; i++) { const double v = 4000 * gauss(); pcm[i] = (int16_t)v; }
	V("solo ruido: nada", oye(400000, &m) == 0);
	const char *g = getenv("ACARS_GRAB");
	if (g) { FILE *f = fopen(g, "rb"); if (f) { const int ns = (int)fread(pcm, 2, 400000, f); fclose(f); acars_inicio(); for (int i = 0; i < ns; i += 64) { acars_muestras(pcm + i, ns - i < 64 ? ns - i : 64); if (acars_saca(&m)) printf("%6.1f s %s %s %s %s: %.60s\n", (double)i / ACARS_FS, m.de_tierra ? "tierra" : "avión ", m.matricula, m.vuelo, m.etiqueta, m.texto); } printf("%u buenos de %u\n", (unsigned)acars_cuenta.buenos, (unsigned)acars_cuenta.bloques); } }
	printf("acars: %d comprobaciones, %d fallos\n", n, fails);
	return fails != 0;
}
