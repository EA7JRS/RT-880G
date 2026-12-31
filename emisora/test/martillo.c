/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El martillo: la emisora entera a golpes al azar, con vigilancia de memoria. Todas las teclas con todos los gestos,
 * tramas buenas, estropeadas y basura, GPS con frases rotas, grupos RDS inventados, niveles, búsquedas, la PTT, el
 * manipulador y ajustes dañados, pintando la pantalla por el camino. Con la emisión cerrada no puede salir ni una trama;
 * con ella abierta (solo aquí, en el PC), las que salgan han de caber. Lo que pide al receptor pasa por lineal.c y silen.c.
 *   build/martillo [vueltas] [semilla] [tx] */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ax25.h"
#include "gps.h"
#include "mando.h"
#include "rds.h"
#include "memoria.h"
#include "pantalla.h"
#include "bandas.h"
#include "vorid.h"
#include "modem.h"
#include "lineal.h"
#include "silen.h"
static color_t A[ALTO][ANCHO];
static void a_ram(int x, int y, int w, int h, const color_t *p, int salto, void *ctx)
{
	color_t (*d)[ANCHO] = ctx;
	if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > ANCHO || y + h > ALTO) { printf("FUERA %d %d %d %d\n", x, y, w, h); abort(); }
	for (int j = 0; j < h; j++) memcpy(&d[y + j][x], p + j * salto, (size_t)w * sizeof *p);
}
static uint32_t X = 1; static uint32_t tk_; uint32_t board_ticks(void) { return tk_ += 84000u; }
static uint32_t R(void) { X ^= X << 13; X ^= X >> 17; X ^= X << 5; return X; }
static void nmea(const char *s, int rompe)
{
	unsigned char x = 0; char l[160];
	for (const char *p = s; *p; p++) x ^= (unsigned char)*p;
	snprintf(l, sizeof l, "$%s*%02X\r\n", s, x);
	for (char *p = l; *p; p++) { if (rompe && R() % 23 == 0) *p = (char)R(); gps_byte(*p); }
}
static mando_t M; static refresco_t r;
static const char *const T[] = { "!3640.12N/00608.40W>210/045/A=000180En ruta", "=3643.30N\\00626.10W#Digi", "@251430z3627.60N/00612.30W_225/012g018t057r001h72b10182Estacion",
	">sin posicion", "!8959.99N/17959.99E-polo", ";OBJETO123*111111z3645.00N/00604.00WrT088", ":EA7JRS-7 :mensaje largo largo largo largo fin 7{12", ":BLN1     :boletin", ":EA7JRS-7 :ack12", ":EA7JRS-7 :rej12",
	"`(_fn\"Oj/]TEST", "'(_fn\"Oj/]", "$GPRMC,092204.999,A,4250.5589,S,14718.5084,E,0.00,89.68,211200,,*25", "T#005,199,000,255,073,123,01101001", ":EA7JRS-7 :PARM.A,B,C", "}EA1AA>APRS,TCPIP*:!3640.12N/00608.40W>", "/092345z4903.50N/07201.75W>Test", "!/5L!!<*e7>7P[", "_10090556c220s004g005t077r000p000P000h50b09900wRSW", ")AID #2!4903.50N/07201.75WA", "?APRS?", "<IGATE,MSG_CNT=1", "{Q1qwerty", "[IO91SX]35", "%test" };
int main(int argc, char **argv)
{
	const long N = argc > 1 ? atol(argv[1]) : 300000; X = argc > 2 ? (uint32_t)atol(argv[2]) : 7; const uint32_t sem = X;
	static const memoria_t mem[] = { { "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } }, { "AIR", { 125650000u, 0, 0, M_AM, 0, 25000u, 0 } } };
	mando_inicio(&M, 0, mem, 2, X);
	uint8_t f[400]; long salen = 0; int tx = argc > 3;
	static lineal_rx_t agc; static silen_t sil; lineal_empieza(&agc);
	for (long i = 0; i < N; i++) {
		const uint32_t a = R();
		M.v.tx_abierta = (uint8_t)(tx && (i / 5000) % 2);
		switch (a % 16) {
		default: { const int tk = (int)(R() % N_TECLAS), g = (int)(R() % 4); mando_tecla(&M, (pulsa_t){ (uint8_t)tk, (uint8_t)g }); break; }
		case 9: { char l[260]; snprintf(l, sizeof l, "EA%uZZ%c-%u>APLJRT%s:%s", R() % 10, 'A' + (int)(R() % 26), R() % 16, R() % 3 ? ",EA1ABC-10*" : "", T[R() % (sizeof T / sizeof T[0])]);
			if (R() % 4 == 0) for (int k = 0, z = (int)strlen(l); k < 3; k++) l[R() % (unsigned)z] = (char)(R() % 4 ? 32 + R() % 95 : R());
			const int k = ax25_from_tnc2(l, f, sizeof f); if (k > 0) { if (R() % 2) mando_oida(&M, f, k); else mando_oida_tono(&M, f, k, (uint16_t)R()); } break; }
		case 10: { const int k = (int)(R() % 340); for (int j = 0; j < k; j++) f[j] = (uint8_t)R(); mando_oida(&M, f, R() % 5 ? k : -(int)(R() % 3)); break; }
		case 11: mando_senal(&M, (int)(R() % 300) - 200, (int)(R() % 2)); break;
		case 12: if (R() % 8 == 0) mando_emisora(&M, R() % 3 ? 87500000u + R() % 21000000u : R() % 2 ? 0 : R()); else if (R() % 3 == 0) (void)mando_nivel(&M, R(), (int)(R() % 200) - 160); else rds_group((uint16_t)(R() % 16), (uint16_t)R(), (uint16_t)R(), (uint16_t)R(), (uint16_t)R()); break;
		case 13: { char b[140]; const unsigned t = R() % 86400u;
			snprintf(b, sizeof b, "GNGGA,%02u%02u%02u.000,%04u.%04u,%c,%05u.%04u,%c,%u,09,1.1,%d.4,M,,M,,", t / 3600, t / 60 % 60, t % 60, R() % 9100, R() % 10000, "NS"[R() % 2], R() % 18100, R() % 10000, "EW"[R() % 2], R() % 3, (int)(R() % 12000) - 500); nmea(b, R() % 6 == 0);
			snprintf(b, sizeof b, "GNRMC,%02u%02u%02u.000,%c,%04u.%04u,%c,%05u.%04u,%c,%u.%02u,%u.%u,%02u%02u%02u,,,A,V", t / 3600, t / 60 % 60, t % 60, "AV"[R() % 2], R() % 9100, R() % 10000, "NS"[R() % 2], R() % 18100, R() % 10000, "EW"[R() % 2], R() % 300, R() % 100, R() % 360, R() % 10, 1 + R() % 31, 1 + R() % 12, R() % 100); nmea(b, R() % 6 == 0);
			if (R() % 3 == 0) nmea("GPGSV,3,1,11,03,03,111,00,04,15,270,00,06,01,010,00,13,06,292,00", R() % 4 == 0);
			gps_tick(R() % 3000); break; }
		case 14: switch (R() % 6) { case 0: mando_ptt(&M); break; case 1: mando_funcion(&M, (int)(R() % 80) - 5); break; case 2: mando_scan(&M, (int)(R() % 3) - 1); break; case 3: (void)mando_manipula(&M, R() % 40, (int)(R() % 2), (int)(R() % 2)); break;
			case 4: { char s[40]; for (int j = 0; j < 39; j++) s[j] = (char)(32 + R() % 95); s[R() % 40] = 0; s[39] = 0; mando_aviso(&M, s); break; } default: (void)mando_tono(&M); (void)mando_luz(&M); (void)mando_luz_teclas(&M); (void)mando_region(&M); break; } break;
		}
		const int nt = mando_tic(&M, R() % 8 ? R() % 50 : R() % 70000, f, R() % 2 ? (int)sizeof f : (int)(R() % 40));
		if (nt) { salen++; if (!M.v.tx_abierta) { printf("TRAMA CON TX CERRADA %ld\n", i); return 1; } if (nt < 0 || nt > (int)sizeof f) { printf("LARGO %d\n", nt); return 1; } }
		const sintonia_t q = mando_sintonia(&M);
		if (q.modo >= N_MODOS) { printf("MODO %d\n", q.modo); return 1; }
		lineal_t lin; const bool es = lineal_de((modo_t)q.modo, q.hz, &M.aj, &lin); (void)receptor_de(q.hz, (modo_t)q.modo);
		int dbm = 0; if (es) { (void)lineal_lee(&agc, lin.fi_cero, M.aj.son.sql, R() % 600, (int)(R() % 128), &dbm); (void)lineal_palabra(agc.i); (void)lineal_db(agc.i); if (R() % 50 == 0) lineal_empieza(&agc); }
		else (void)silen_lee(&sil, M.aj.son.sql, q.hz, (int)(R() % 200) - 160, (int)(R() % 128));
		if (i % 37 == 0) refrescar(&r, pantalla, &M.v, a_ram, A);
		if (M.v.cual >= N_PANTALLAS || M.n_hist > 8 || M.v.grupo >= N_GRUPOS || !modo_vale(vfo_ahora(&M.vfo)->hz, (modo_t)vfo_ahora(&M.vfo)->modo)) { printf("MALA %ld cual %d hist %d grupo %d\n", i, M.v.cual, M.n_hist, M.v.grupo); return 1; }
		if (R() % 20000 == 0) { static ajustes_t g; g = M.aj; if (R() % 2) ajustes_sella(&g); mando_inicio(&M, R() % 3 ? &g : 0, mem, (int)(R() % 3), R()); }
		if (tx && R() % 3000 == 0) {            /* con indicativo y baliza, para que haya algo que emitir */
			strcpy(M.aj.bcn.indicativo, "EA7JRS"); M.aj.bcn.ssid = 7; M.aj.bcn.modo = (uint8_t)(1 + R() % 2); M.aj.bcn.cada_s = 60;
			ajustes_sella(&M.aj); aprs_config(&M.aprs, &M.aj.bcn);
		}
	}
	if (tx && N >= 100000 && !salen) { printf("con la emision abierta no ha salido ninguna trama\n"); return 1; }
	printf("martillo: %ld vueltas, semilla %u%s, %ld tramas, 0 fallos\n", N, sem, tx ? ", emision abierta" : "", salen);
	return 0;
}
