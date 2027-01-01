/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* KISS: lo que sale vuelve a entrar igual, con todos los bytes; las órdenes, y la basura que no ha de pasar */
#include "../src/kiss.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int hechas, fallos;
#define V(c) do { hechas++; if (!(c)) { fallos++; printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
static uint8_t sal[1024]; static int ns;
static void pon(uint8_t c) { if (ns < (int)sizeof sal) sal[ns++] = c; }
static int dir(uint8_t *o, const char *c, int ssid, int fin) { for (int i = 0; i < 6; i++) o[i] = (uint8_t)((i < (int)strlen(c) ? c[i] : ' ') << 1); o[6] = (uint8_t)(0x60 | ssid << 1 | fin); return 7; }
static int trama(uint8_t *f, const char *info, int vias)
{
	int n = dir(f, "APZ880", 0, 0); n += dir(f + n, "EA7JRS", 7, !vias);
	for (int i = 0; i < vias; i++) n += dir(f + n, "WIDE1", 1, i == vias - 1);
	f[n++] = 0x03; f[n++] = 0xF0;
	memcpy(f + n, info, strlen(info)); return n + (int)strlen(info);
}
int main(void)
{
	uint8_t f[400]; kiss_rx_t k; kiss_par_t p; memset(&k, 0, sizeof k); kiss_par_fabrica(&p);
	V(p.txdelay == 30 && p.p == 63 && p.slot == 10 && p.cola == 10 && !p.duplex);
	/* ida y vuelta, con los dos bytes que se escapan dentro */
	int n = trama(f, "!3641.00N/00608.00W>hola \xC0 y \xDB fin", 2);
	ns = 0; kiss_saca(f, n, pon);
	V(sal[0] == 0xC0 && sal[1] == 0 && sal[ns - 1] == 0xC0 && ns == n + 3 + 2);
	for (int i = 2; i < ns - 1; i++) V(sal[i] != 0xC0);
	int r = 0, veces = 0;
	for (int i = 0; i < ns; i++) { const int q = kiss_byte(&k, sal[i]); if (q) { r = q; veces++; } }
	V(veces == 1 && r == n + 1 && k.b[0] == 0 && !memcmp(k.b + 1, f, (size_t)n));
	V(kiss_mira(&p, k.b, r) == KISS_DATOS);
	/* banderas seguidas: ninguna trama; basura antes de la primera bandera: tampoco */
	memset(&k, 0, sizeof k);
	for (const char *s = "RT-880G emisora\r\n"; *s; s++) V(!kiss_byte(&k, (uint8_t)*s));
	V(!kiss_byte(&k, 0xC0) && !kiss_byte(&k, 0xC0) && !kiss_byte(&k, 0xC0));
	/* órdenes */
	const uint8_t o1[] = { 0xC0, 0x01, 50, 0xC0, 0x02, 255, 0xC0, 0x03, 5, 0xC0, 0x04, 2, 0xC0, 0x05, 1, 0xC0, 0x06, 9, 9, 0xC0, 0xFF, 0xC0 };
	int ordenes = 0;
	for (unsigned i = 0; i < sizeof o1; i++) { const int q = kiss_byte(&k, o1[i]); if (q) { V(kiss_mira(&p, k.b, q) == KISS_ORDEN); ordenes++; } }
	V(ordenes == 7 && p.txdelay == 50 && p.p == 255 && p.slot == 5 && p.cola == 2 && p.duplex == 1);
	/* otro puerto, trama corta, dirección con minúsculas o sin fin: malas */
	uint8_t b[400]; b[0] = 0x10; memcpy(b + 1, f, (size_t)n); V(kiss_mira(&p, b, n + 1) == KISS_MALA);
	b[0] = 0; V(kiss_mira(&p, b, n + 1) == KISS_DATOS); V(kiss_mira(&p, b, 10) == KISS_MALA); V(kiss_mira(&p, b, 0) == KISS_NADA);
	b[3] = (uint8_t)('z' << 1); V(kiss_mira(&p, b, n + 1) == KISS_MALA); b[3] = f[2];
	b[1 + 6] |= 1; V(kiss_mira(&p, b, n + 1) == KISS_MALA); b[1 + 6] &= 0xFE;     /* fin tras una sola dirección */
	for (int i = 0; i < 3; i++) b[1 + 7 * (i + 1) + 6] &= 0xFE;     /* sin fin */
	V(kiss_mira(&p, b, n + 1) == KISS_MALA);
	/* escape mal hecho y trama larga de más: se pierden enteras, y la siguiente entra bien */
	memset(&k, 0, sizeof k);
	const uint8_t mal[] = { 0xC0, 0x00, 'A', 0xDB, 'B', 'C', 0xC0 };
	for (unsigned i = 0; i < sizeof mal; i++) V(!kiss_byte(&k, mal[i]));
	const uint8_t medio[] = { 0x00, 'A', 0xDB, 0xC0 };
	for (unsigned i = 0; i < sizeof medio; i++) V(!kiss_byte(&k, medio[i]));
	V(!kiss_byte(&k, 0));
	for (int i = 0; i < 2000; i++) V(!kiss_byte(&k, 'A'));
	V(!kiss_byte(&k, 0xC0));
	V(!kiss_byte(&k, 0));
	for (int i = 0; i < KISS_MAX; i++) V(!kiss_byte(&k, 'A'));
	V(kiss_byte(&k, 0xC0) == KISS_MAX + 1);
	ns = 0; kiss_saca(f, n, pon); r = 0;
	for (int i = 0; i < ns; i++) { const int q = kiss_byte(&k, sal[i]); if (q) r = q; }
	V(r == n + 1 && !memcmp(k.b + 1, f, (size_t)n));
	/* al azar: lo que entra, sale; y bytes cualesquiera no rompen nada */
	srand(880);
	for (int v = 0; v < 2000; v++) {
		const int m = 16 + rand() % (KISS_MAX - 16);
		for (int i = 0; i < m; i++) f[i] = (uint8_t)rand();
		ns = 0; kiss_saca(f, m, pon); r = 0;
		for (int i = 0; i < ns; i++) { const int q = kiss_byte(&k, sal[i]); if (q) r = q; }
		V(r == m + 1 && !memcmp(k.b + 1, f, (size_t)m));
	}
	for (int i = 0; i < 200000; i++) { const int q = kiss_byte(&k, (uint8_t)(rand() % 5 ? rand() : 0xC0)); if (q) { V(q <= KISS_MAX + 1); (void)kiss_mira(&p, k.b, q); } }
	printf("kiss: %d comprobaciones, %d fallos\n", hechas, fallos);
	return fallos != 0;
}
