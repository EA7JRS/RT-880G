/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <math.h>
#include "cb27.h"
#include "espurias.h"
#include "afsk12.h"
#include "aprs.h"
#include "cwkeyer.h"
#include "ax25.h"
#include "gps.h"
#include "mando.h"
#include "sonido.h"
#include "adsp.h"
#include "rds.h"
#include "memoria.h"
#include "satelites.h"
#include "analog.h"
#include "vor.h"
#include "vorid.h"
#include "geo.h"
#include "pantalla.h"
#include "smeter.h"
#include "../sim/aire.h"
/* La pantalla que se apaga sola no deja ver nada en las pruebas: siempre encendida, salvo donde se prueba */
/* ...y sin tarjeta emergente: se quedaría la primera tecla. Tiene su prueba aparte */
#define mando_inicio(m, ...) (mando_inicio((m), __VA_ARGS__), (m)->aprs.bcn.cfg.popup = 0, (m)->aj.bcn.popup = 0, (m)->aj.luz = 0)
#define memoria_arranca(e, m, ...) (memoria_arranca((e), (m), __VA_ARGS__), (m)->aprs.bcn.cfg.popup = 0, (m)->aj.bcn.popup = 0, (m)->aj.luz = 0)

static int n, mal;
#define V(c) do { n++; if (!(c)) { mal++; printf("FALLO %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

/* ---- GPS de mentira, por el lector de verdad ---- */
static void nmea(const char *s)
{
	unsigned char x = 0; char l[128];
	for (const char *p = s; *p; p++) x ^= (unsigned char)*p;
	snprintf(l, sizeof l, "$%s*%02X\r\n", s, x);
	for (const char *p = l; *p; p++) gps_byte(*p);
}
static void gps_seg(int t, double kmh, double rumbo)    /* t: segundo del día; una lectura completa y un segundo de reloj */
{
	char b[120];
	const int h = t / 3600 % 24, m = t / 60 % 60, s = t % 60;
	snprintf(b, sizeof b, "GNGGA,%02d%02d%02d.000,3631.7800,N,00617.5440,W,1,09,1.1,23.4,M,,M,,", h, m, s); nmea(b);
	nmea("GNGSA,A,3,03,06,11,14,19,22,07,10,21,,,,1.9,1.1,1.5,1");
	snprintf(b, sizeof b, "GNRMC,%02d%02d%02d.000,A,3631.7800,N,00617.5440,W,%.2f,%.1f,251226,,,A,V", h, m, s, kmh / 1.852, rumbo); nmea(b);
	gps_tick(1000);
}
static int reloj(void) { return gps.hour * 3600 + gps.minute * 60 + gps.second; }
static bcn_cfg_t cfg(int modo, int cada)
{
	bcn_cfg_t c;
	memset(&c, 0, sizeof c);
	strcpy(c.indicativo, "EA7JRS"); c.ssid = 7; strcpy(c.ruta, "WIDE1-1,WIDE2-1"); strcpy(c.comentario, "RT-880G");
	c.modo = (uint8_t)modo; c.cada_s = (uint16_t)cada; c.turno_s = TURNO_AUTO; c.hora = 1; c.altitud = 1;
	return c;
}

static void bandas_y_tx(void)
{
	for (int r = 3; r >= 1; r--) for (int i = 0; i < n_bandas; i++) {      /* acaba en la Región 1, que es la de fábrica */
		const banda_t *q = banda(i);
		bandas_region(r); q = banda(i);
		if (!q->a) { V(banda_de(q->inicio) != i); continue; }           /* en esa región no existe */
		V(q->de < q->a && q->inicio >= q->de && q->inicio <= q->a);
		V(modo_vale(q->inicio, (modo_t)q->modo));
		V(banda_de(q->inicio) == i);
	}
	V(receptor_de(7100000, M_LSB) == RX_SI4732); V(receptor_de(145500000, M_FM) == RX_BK4819);
	V(receptor_de(145500000, M_USB) == RX_BK4819 && receptor_de(144050000, M_CW) == RX_BK4819 && receptor_de(28030000, M_CW) == RX_BK4819 && receptor_de(27999999, M_CW) == RX_SI4732 && receptor_de(14200000, M_USB) == RX_SI4732 && receptor_de(700000000, M_USB) == RX_NINGUNO && receptor_de(1296000000, M_CW) == RX_NINGUNO); V(receptor_de(98000000, M_WFM) == RX_SI4732);
	V(receptor_de(121500000, M_AM) == RX_BK4819); V(receptor_de(700000000, M_FM) == RX_NINGUNO);
	/* CB-27 (EN 300 433): los 40 canales CEPT, sus límites, y cerrada sin la conformidad */
	V(cb_hz(1) == 26965000u && cb_hz(9) == 27065000u && cb_hz(19) == 27185000u && cb_hz(22) == 27225000u && cb_hz(23) == 27255000u && cb_hz(24) == 27235000u && cb_hz(40) == 27405000u && !cb_hz(0) && !cb_hz(41));
	{ int dist = 1; for (int a = 1; a <= CB_CANALES; a++) { V(cb_canal(cb_hz(a)) == a && cb_en_banda(cb_hz(a)) && cb_hz(a) % CB_SEP_HZ == 5000u); for (int b = a + 1; b <= CB_CANALES; b++) dist &= cb_hz(a) != cb_hz(b); } V(dist); }
	V(!cb_canal(26995000u) && !cb_canal(27045000u) && !cb_canal(27095000u) && !cb_canal(27145000u) && !cb_canal(27195000u) && !cb_canal(27066000u));
	V(cb_permiso(27065000u, CB_FM, 4000, 1) == CB_SI && cb_permiso(27065000u, CB_FM, 4001, 1) == CB_POTENCIA && cb_permiso(27065000u, CB_AM, 4000, 1) == CB_SI);
	V(cb_permiso(27065000u, CB_SSB, 12000, 1) == CB_SI && cb_permiso(27065000u, CB_SSB, 12001, 1) == CB_POTENCIA && cb_permiso(27065000u, CB_OTRA, 100, 1) == CB_NO_MODO);
	V(cb_permiso(27065000u, CB_FM, 1000, 0) == CB_SIN_CE && cb_permiso(27045000u, CB_FM, 1000, 1) == CB_NO_CANAL && !CB27_CONFORME);
	/* espurias, tablas 2 a 4 y 6; y lo que piden los armónicos con 4 W: el 2.º (54 MHz) y el 4.º (108 MHz) caen en
	 * radiodifusión, −54 dBm, es decir 90 dB por debajo de la portadora */
	V(cb_espuria_ddbm(53930000u, 26965000u, 1) == -540 && cb_espuria_ddbm(80895000u, 26965000u, 1) == -360 && cb_espuria_ddbm(1500000000u, 26965000u, 1) == -300);
	V(cb_espuria_ddbm(600000000u, 27405000u, 1) == -540 && cb_espuria_ddbm(150000000u, 27405000u, 1) == -360 && cb_espuria_ddbm(47000000u, 27405000u, 1) == -540);
	V(cb_espuria_ddbm(53930000u, 26965000u, 0) == -570 && cb_espuria_ddbm(1500000000u, 26965000u, 0) == -470);
	V(cb_espuria_ddbm(26990000u, 26965000u, 1) == 0 && cb_espuria_ddbm(26991000u, 26965000u, 1) == -360);
	V(cb_armonico_ddbc(26965000u, 2, 4000) == -901 && cb_armonico_ddbc(26965000u, 3, 4000) == -721 && cb_armonico_ddbc(27405000u, 4, 4000) == -901);   /* 4 W = 36,02 dBm, hacia arriba */
	V(cb_armonico_ddbc(27205000u, 2, 12000) == -948 && cb_armonico_ddbc(27205000u, 2, 1000) == -840 && cb_armonico_ddbc(27205000u, 2, 5) == -610 && !cb_armonico_ddbc(27205000u, 1, 4000));
	/* aficionados, apéndice 3 de la UIT: bajo 30 MHz, 43 + 10·log P o 50 dB; desde 30, o 70. Con 10 W en HF piden 50 dB, y el
	 * 2.º armónico de fábrica (DESMONTAJES) se queda a 29,3 dB en 17 m, 28 en 15 m, 23,8 en 12 m y 13,8 en 10 m */
	V(db10_mw(10000) == 400 && db10_mw(1000) == 300 && db10_mw(4000) == 361 && db10_mw(1) == 0 && db10_mw(0) == 0 && db10_mw(5) == 70);
	V(af_atenuacion_ddb(18080000u, 10000) == 500 && af_atenuacion_ddb(18080000u, 1000) == 430 && af_atenuacion_ddb(29000000u, 5000) == 500);
	V(af_atenuacion_ddb(145000000u, 5000) == 500 && af_atenuacion_ddb(145000000u, 25000) == 570 && af_atenuacion_ddb(435000000u, 200000) == 661 && af_atenuacion_ddb(435000000u, 1000000) == 700);
	V(af_filtro_ddb(18080000u, 10000, -207) == 293 && af_filtro_ddb(21030000u, 10000, -220) == 280 && af_filtro_ddb(24900000u, 10000, -262) == 238 && af_filtro_ddb(28050000u, 10000, -362) == 138);
	V(af_filtro_ddb(435000000u, 5000, -289) == 211 && af_filtro_ddb(28050000u, 10000, -620) == 0);
	V(!cb_en_banda(26959999u) && cb_en_banda(26960000u) && cb_en_banda(27410000u) && !cb_en_banda(27410001u) && !strcmp(cb_motivo(CB_SIN_CE), "CB: RX ONLY"));
	/* Región 1. La portadora, en un tramo que lo admita; y la señal entera, dentro de la banda */
	#define P(hz, an, q) tx_permiso(hz, an, q)
	V(P(145500000, 12000, TX_FM) == TX_SI); V(P(144500000, 12000, TX_FM) == TX_SI); V(P(144499999, 12000, TX_FM) == TX_SEGMENTO);
	V(P(145994000, 12000, TX_FM) == TX_SI); V(P(145994001, 12000, TX_FM) != TX_SI); V(P(146000000, 12000, TX_FM) != TX_SI);
	V(P(144300000, 12000, TX_FM) == TX_SEGMENTO); V(P(146006001, 12000, TX_FM) == TX_FUERA); V(P(147000000, 12000, TX_FM) == TX_FUERA);
	V(P(29600000, 6000, TX_FM) == TX_SI); V(P(29400000, 6000, TX_FM) == TX_SEGMENTO); V(P(29150000, 6000, TX_FM) == TX_SI); V(P(29515000, 6000, TX_FM) == TX_SEGMENTO);
	V(P(51510000, 12000, TX_FM) == TX_EQUIPO); V(P(70200000, 12000, TX_FM) == TX_EQUIPO); V(P(433500000, 12000, TX_FM) == TX_MEDIR);
	V(P(432200000, 12000, TX_FM) == TX_SEGMENTO); V(P(223500000, 12000, TX_FM) == TX_FUERA); V(P(53000000, 12000, TX_FM) == TX_FUERA);
	V(P(156800000, 12000, TX_FM) == TX_FUERA); V(P(446006250, 12000, TX_FM) == TX_FUERA); V(P(27065000, 6000, TX_FM) == TX_CB); V(P(27060000, 6000, TX_FM) == TX_SEGMENTO); V(!strcmp(tx_motivo(TX_CB, TX_FM), "CB: RX ONLY"));
	V(P(0, 12000, TX_FM) == TX_FUERA); V(P(0xFFFFFFFFu, 12000, TX_FM) == TX_FUERA); V(P(5, 12000, TX_FM) == TX_FUERA);
	/* APRS, que sale solo: donde el plan pone datos y deja estaciones sin operador */
	V(P(144800000, 12000, TX_DATOS) == TX_SI); V(P(144600000, 12000, TX_DATOS) == TX_SEGMENTO); V(P(145500000, 12000, TX_DATOS) == TX_SEGMENTO);
	V(P(432500000, 12000, TX_DATOS) == TX_MEDIR); V(P(29250000, 6000, TX_DATOS) == TX_SI); V(P(29150000, 6000, TX_DATOS) == TX_SEGMENTO);
	/* Telegrafía: su tramo de 10 m, y los de 2 m y 70 cm del plan; nunca en las balizas. Por debajo de 10 m, la radio no llega */
	V(P(28030000, CW_ANCHO, TX_CW) == TX_SI); V(P(28000100, CW_ANCHO, TX_CW) == TX_SI); V(P(28000099, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(28070000, CW_ANCHO, TX_CW) == TX_SI);
	V(P(28070001, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(28200000, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(29600000, CW_ANCHO, TX_CW) == TX_SEGMENTO);
	V(P(144050000, CW_ANCHO, TX_CW) == TX_SI); V(P(144450000, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(145500000, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(432050000, CW_ANCHO, TX_CW) == TX_MEDIR);
	V(P(14050000, CW_ANCHO, TX_CW) == TX_EQUIPO); V(P(10110000, CW_ANCHO, TX_CW) == TX_EQUIPO);
	/* 17, 15 y 12 m: telegrafía en sus tramos, tras medir */
	V(P(18070000, CW_ANCHO, TX_CW) == TX_MEDIR && P(18095000, CW_ANCHO, TX_CW) == TX_SEGMENTO && P(18120000, CW_ANCHO, TX_CW) == TX_SEGMENTO && P(18068000, CW_ANCHO, TX_CW) == TX_SEGMENTO);
	V(P(21050000, CW_ANCHO, TX_CW) == TX_MEDIR && P(21000100, CW_ANCHO, TX_CW) == TX_MEDIR && P(21200000, CW_ANCHO, TX_CW) == TX_SEGMENTO && P(21300000, 6000, TX_FM) == TX_SEGMENTO);
	V(P(24900000, CW_ANCHO, TX_CW) == TX_MEDIR && P(24950000, CW_ANCHO, TX_CW) == TX_SEGMENTO && P(25000000, CW_ANCHO, TX_CW) == TX_FUERA && receptor_de(24900000u, M_CW) == RX_SI4732);
	V(P(6000000, CW_ANCHO, TX_CW) == TX_FUERA); V(P(27065000, CW_ANCHO, TX_CW) == TX_SEGMENTO); V(P(14050000, 6000, TX_FM) == TX_FUERA);
	V(!strcmp(tx_motivo(TX_SEGMENTO, TX_CW), "NO CW HERE") && !strcmp(tx_motivo(TX_SEGMENTO, TX_DATOS), "NO DATA HERE") && !strcmp(tx_motivo(TX_SEGMENTO, TX_FM), "NO FM HERE"));
	V(!strcmp(tx_motivo(TX_SI, TX_CW), "TX BAND") && !strcmp(tx_motivo((permiso_t)99, TX_FM), "RX ONLY"));
	/* Región 2: 2 m hasta 148, 1,25 m, 70 cm de 420 a 450, 6 m hasta 54 y sin 4 m; APRS en 144,390 */
	bandas_region(2); V(bandas_region_ahora() == 2);
	V(P(146520000, 12000, TX_FM) == TX_SI); V(P(147000000, 12000, TX_FM) == TX_SI); V(P(147994000, 12000, TX_FM) == TX_SI); V(P(147994001, 12000, TX_FM) == TX_SEGMENTO); V(P(148006001, 12000, TX_FM) == TX_FUERA);
	V(P(144390000, 12000, TX_DATOS) == TX_SI); V(P(144800000, 12000, TX_DATOS) == TX_SEGMENTO); V(P(144200000, 12000, TX_FM) == TX_SEGMENTO); V(P(144200000, CW_ANCHO, TX_CW) == TX_SI);
	V(P(223500000, 12000, TX_FM) == TX_MEDIR); V(P(446000000, 12000, TX_FM) == TX_MEDIR); V(P(425000000, 12000, TX_FM) == TX_SEGMENTO); V(P(451000000, 12000, TX_FM) == TX_FUERA);
	V(P(52525000, 12000, TX_FM) == TX_EQUIPO); V(P(53500000, 12000, TX_FM) == TX_EQUIPO); V(P(70200000, 12000, TX_FM) == TX_FUERA);
	V(P(29150000, 6000, TX_FM) == TX_SEGMENTO); V(P(29250000, 6000, TX_FM) == TX_SI); V(P(29600000, 6000, TX_FM) == TX_SI); V(P(28030000, CW_ANCHO, TX_CW) == TX_SI);
	V(banda_de(147000000) == banda_de(145000000) && banda_de(223500000) >= 0 && !strcmp(banda(banda_de(223500000))->nombre, "1.25 m") && banda_de(70200000) < 0);
	V(!strcmp(banda(banda_de(446006250))->nombre, "70 cm") && banda(banda_de(1000000))->paso == 10000u && banda(banda_de(3950000))->a == 4000000u && banda_de(7250000) == banda_de(7100000));
	/* Región 3: 2 m hasta 148 y 70 cm de 430 a 440, casi todo para todos los modos */
	bandas_region(3);
	V(P(147000000, 12000, TX_FM) == TX_SI); V(P(144640000, 12000, TX_DATOS) == TX_SI); V(P(144020000, 12000, TX_FM) == TX_SEGMENTO); V(P(144020000, CW_ANCHO, TX_CW) == TX_SI);
	V(P(438500000, 12000, TX_FM) == TX_MEDIR); V(P(445000000, 12000, TX_FM) == TX_FUERA); V(P(53000000, 12000, TX_FM) == TX_EQUIPO); V(P(223500000, 12000, TX_FM) == TX_FUERA);
	V(P(29150000, 6000, TX_FM) == TX_SI); V(P(29515000, 6000, TX_FM) == TX_SI); V(P(29400000, 6000, TX_FM) == TX_SEGMENTO); V(P(28030000, CW_ANCHO, TX_CW) == TX_SI);
	V(banda_de(223500000) < 0 && banda_de(446006250) < 0 && banda(banda_de(3850000))->a == 3900000u && banda(banda_de(1000000))->paso == 9000u);
	bandas_region(7); V(bandas_region_ahora() == 1); bandas_region(0); V(bandas_region_ahora() == 1);   /* una región que no existe: la 1, la más estrecha */
	V(banda_de(147000000) < 0 && banda_de(223500000) < 0 && !strcmp(banda(banda_de(446006250))->nombre, "PMR") && !banda(-1)->a && !banda(n_bandas)->a);
	/* Barrido en las tres regiones: nunca se da permiso con parte de la señal fuera de las bandas que la radio emite limpio */
	int fuera = 0;
	for (int r = 3; r >= 1; r--) {
		bandas_region(r);
		for (uint32_t f = 1000000; f < 1000000000u; f += 1250) {
			const uint32_t tope = r == 1 ? 146000000u : 148000000u;
			for (int q = 0; q < 3; q++) {
				const uint32_t an = q == TX_CW ? CW_ANCHO : 12000u, a = f - an / 2, b = f + an / 2;
				if (P(f, an, (tx_tipo_t)q) != TX_SI) continue;
				if (a >= 144000000 && b <= tope) continue;
				if (q == TX_CW ? a >= 28000000 && f <= 28070000 : a >= 29094000 && b <= 29700000) continue;
				fuera++;
			}
		}
	}
	V(fuera == 0);
	#undef P
}
static void vfos(void)
{
	static const memoria_t mem[2] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } }, { "DOS", { 145600000u, -600000, 885, M_FM, 0, 12500u, 0 } } };
	vfo_t v;
	char t[12];
	vfo_inicio(&v, mem, 2);
	V(vfo_ahora(&v)->hz == 145500000 && v.l[1].c.hz == 433500000);
	vfo_girar(&v, 1); V(vfo_ahora(&v)->hz == 145512500); vfo_girar(&v, -2); V(vfo_ahora(&v)->hz == 145487500);
	vfo_poner(&v, 145505000); vfo_girar(&v, 1); V(vfo_ahora(&v)->hz == 145512500);
	vfo_poner(&v, 145505000); vfo_girar(&v, -1); V(vfo_ahora(&v)->hz == 145500000);
	vfo_poner(&v, 146000000); vfo_girar(&v, 1); V(vfo_ahora(&v)->hz == 144000000); vfo_girar(&v, -1); V(vfo_ahora(&v)->hz == 146000000);
	const char *s;
	int r = 0;
	for (s = "145775"; *s; s++) r = vfo_tecla(&v, *s);
	V(r == 1 && vfo_ahora(&v)->hz == 145775000 && !v.n_tecleo);
	for (s = "145.6125E"; *s; s++) r = vfo_tecla(&v, *s);
	V(r == 1 && vfo_ahora(&v)->hz == 145612500);
	for (s = "7.1E"; *s; s++) r = vfo_tecla(&v, *s);
	V(r == 1 && vfo_ahora(&v)->hz == 7100000 && vfo_ahora(&v)->modo == M_LSB);
	for (s = "700E"; *s; s++) r = vfo_tecla(&v, *s);
	V(r == -1 && vfo_ahora(&v)->hz == 7100000);
	for (s = "145..5<<<<<<<<<"; *s; s++) V(vfo_tecla(&v, *s) == 0);
	V(!v.n_tecleo); V(vfo_tecla(&v, 'E') == 0);
	V(vfo_poner(&v, 0) == 0 && vfo_poner(&v, 700000000) == 0);
	/* lo que se dejó en una banda sigue ahí al volver; el desplazamiento y el tono no pasan a otra */
	vfo_poner(&v, 145700000); vfo_ahora(&v)->desplaza = -600000; vfo_ahora(&v)->tono = 885;
	V(vfo_tx_hz(vfo_ahora(&v)) == 145100000);
	vfo_banda(&v, 1); V(vfo_ahora(&v)->hz == 156800000 && !vfo_ahora(&v)->desplaza);
	vfo_banda(&v, -1); V(vfo_ahora(&v)->hz == 145700000 && vfo_ahora(&v)->desplaza == -600000 && vfo_ahora(&v)->tono == 885);
	vfo_poner(&v, 433500000); V(!vfo_ahora(&v)->desplaza && !vfo_ahora(&v)->tono);
	int hay = 0;
	for (int i = 0; i < n_bandas; i++) hay += banda(i)->a != 0;
	V(hay == n_bandas - 1);         /* en la Región 1 no hay 1,25 m */
	for (int i = 0; i < hay; i++) { vfo_banda(&v, 1); V(modo_vale(vfo_ahora(&v)->hz, (modo_t)vfo_ahora(&v)->modo) && banda(banda_de(vfo_ahora(&v)->hz))->a); }
	V(vfo_ahora(&v)->hz == 433500000);
	/* en las otras regiones, la vuelta pasa por las suyas y se salta las que no tienen */
	for (int rg = 2; rg <= 3; rg++) {
		int v125 = 0, v4 = 0, pmr = 0;
		bandas_region(rg); hay = 0;
		for (int i = 0; i < n_bandas; i++) hay += banda(i)->a != 0;
		V(hay == (rg == 2 ? n_bandas - 2 : n_bandas - 3));
		for (int i = 0; i < hay; i++) {
			vfo_banda(&v, -1);
			const char *nb = banda(banda_de(vfo_ahora(&v)->hz))->nombre;
			v125 += !strcmp(nb, "1.25 m"); v4 += !strcmp(nb, "4 m"); pmr += !strcmp(nb, "PMR");
			V(modo_vale(vfo_ahora(&v)->hz, (modo_t)vfo_ahora(&v)->modo));
		}
		V(vfo_ahora(&v)->hz == 433500000 && v125 == (rg == 2) && !v4 && !pmr);
	}
	bandas_region(1);
	/* los cuatro modos analógicos, como en el DM-32: FM, AM, banda lateral y telegrafía, también en VHF y UHF */
	V(!vfo_modo_poner(&v, M_WFM)); V(vfo_modo_poner(&v, M_USB) && vfo_modo_poner(&v, M_LSB) && vfo_modo_poner(&v, M_CW) && vfo_modo_poner(&v, M_FM)); vfo_modo(&v, 1); V(vfo_ahora(&v)->modo == M_AM);
	vfo_mr(&v); V(vfo_ahora(&v)->hz == 144800000); vfo_girar(&v, 1); V(vfo_ahora(&v)->tono == 885); vfo_girar(&v, 1); V(vfo_ahora(&v)->hz == 144800000);
	vfo_girar(&v, -1); V(vfo_ahora(&v)->hz == 145600000); vfo_mr(&v); V(vfo_ahora(&v)->hz == 433500000);
	vfo_inicio(&v, 0, 0); vfo_mr(&v); V(!v.l[0].mr);
	vfo_texto(145500000, t); V(!strcmp(t, "145.5000")); vfo_texto(446006250, t); V(!strcmp(t, "446.0062")); vfo_texto(198000, t); V(!strcmp(t, "0.1980"));
	/* ninguna tecla, giro ni banda deja una frecuencia sin receptor */
	uint32_t x = 1; int huerfana = 0;
	vfo_inicio(&v, mem, 2);
	for (int i = 0; i < 200000; i++) {
		x = x * 1103515245u + 12345u;
		const unsigned a = x >> 16;
		switch (a % 6) {
		case 0: case 1: vfo_tecla(&v, "0123456789.<EX"[(a >> 3) % 14]); break;
		case 2: vfo_girar(&v, (int)(a >> 3) % 41 - 20); break;
		case 3: vfo_banda(&v, a & 8 ? 1 : -1); break;
		case 4: vfo_modo(&v, a & 8 ? 1 : -1); break;
		default: if (a & 8) vfo_mr(&v); else vfo_cambiar(&v);
		}
		if (!modo_vale(vfo_ahora(&v)->hz, (modo_t)vfo_ahora(&v)->modo)) huerfana++;
	}
	V(huerfana == 0);
}
static void medidor(void)
{
	V(!strcmp(smeter_de(-73, 7100000).texto, "S9")); V(!strcmp(smeter_de(-93, 145500000).texto, "S9"));
	V(!strcmp(smeter_de(-99, 145500000).texto, "S8")); V(!strcmp(smeter_de(-73, 145500000).texto, "S9+20"));
	V(smeter_de(-160, 145500000).segmentos == 0); V(smeter_de(20, 145500000).segmentos == S_SEGMENTOS); V(smeter_de(-79, 7100000).s == 8);
	int ant = 0;
	for (int d = -160; d <= 30; d++) { const smeter_t m = smeter_de(d, 145500000); V(m.segmentos >= ant && m.segmentos <= S_SEGMENTOS && strlen(m.texto) < sizeof m.texto); ant = m.segmentos; }
}

static void balizas(void)
{
	baliza_t b;
	bcn_cfg_t c = cfg(BCN_FIJA, 600);
	uint8_t f[256];
	aprs_pkt_t p;
	int t = 10 * 3600;

	/* recién encendida, sin GPS: no hay nada que mandar */
	baliza_inicio(&b, &c, 1);
	V(!baliza_hora_vale()); V(baliza_espera(&b, 1) == BCN_SIN_GPS); V(!baliza_trama(&b, f, sizeof f));
	for (int i = 0; i < 3600; i++) V(!baliza_tic(&b, 1000, 1));
	/* la primera posición buena sale en el momento */
	for (int i = 0; i < 5; i++) gps_seg(t++, 0, 0);
	V(baliza_hora_vale() && baliza_espera(&b, 1) == BCN_LISTA); V(baliza_tic(&b, 1000, 1));
	/* con la TX cerrada, nunca */
	V(baliza_espera(&b, 0) == BCN_TX_CERRADA && !baliza_tic(&b, 1000, 0));
	/* la trama, leída de vuelta con el decodificador */
	int k = baliza_trama(&b, f, sizeof f);
	V(k > 0 && aprs_parse(f, k, &p));
	V(!strcmp(p.src, "EA7JRS-7") && !strcmp(p.dst, "APZ880") && p.msg_cap && p.ts);
	V(p.ts_h == gps.hour && p.ts_m == gps.minute && p.ts_s == gps.second);
	V(p.lat >= 3652966 - 10 && p.lat <= 3652966 + 10 && p.lon >= -629240 - 10 && p.lon <= -629240 + 10 && p.alt >= 22 && p.alt <= 24);
	V(k > 38 && memcmp(f + 30, "@", 1) == 0);
	c.hora = 0; baliza_inicio(&b, &c, 1); k = baliza_trama(&b, f, sizeof f); V(k > 0 && f[30] == '=');
	c.hora = 1; c.formato = FMT_COMPRESSED; baliza_inicio(&b, &c, 1); k = baliza_trama(&b, f, sizeof f); V(aprs_parse(f, k, &p) && p.ts && p.lat != APRS_NOPOS);
	c.formato = FMT_MICE; baliza_inicio(&b, &c, 1); k = baliza_trama(&b, f, sizeof f); V(aprs_parse(f, k, &p) && !p.ts && p.lat != APRS_NOPOS);
	c.formato = FMT_PLAIN; strcpy(c.ruta, "WIDE1-1,"); baliza_inicio(&b, &c, 1); (void)baliza_trama(&b, f, sizeof f);
	strcpy(c.ruta, "WIDE1-99"); baliza_inicio(&b, &c, 1); V(!baliza_trama(&b, f, sizeof f));
	c.ruta[0] = 0; baliza_inicio(&b, &c, 1); V(baliza_trama(&b, f, sizeof f) > 0 && f[13] & 1);
	V(!baliza_trama(&b, f, 40));
	c.indicativo[0] = 0; baliza_inicio(&b, &c, 1); V(baliza_espera(&b, 1) == BCN_SIN_INDICATIVO && !baliza_trama(&b, f, sizeof f));

	/* FIJA: entre el 80 y el 100 %, y no siempre igual */
	c = cfg(BCN_FIJA, 600); baliza_inicio(&b, &c, 99);
	int ult = -1, min = 9999, max = 0;
	for (int i = 0; i < 40000; i++) { gps_seg(t++, 0, 0); if (baliza_tic(&b, 1000, 1)) { baliza_hecha(&b); if (ult >= 0) { if (i - ult < min) min = i - ult; if (i - ult > max) max = i - ult; } ult = i; } }
	V(min >= 480 && max <= 600 && max - min > 60);
	/* canal ocupado: otra vez a los 5 s, y luego sigue */
	c.cada_s = 60; baliza_inicio(&b, &c, 3);
	V(baliza_tic(&b, 100, 1)); baliza_ocupado(&b);
	int i = 0; while (!baliza_tic(&b, 100, 1) && i < 1000) i++;
	V(i == 49); baliza_hecha(&b); V(!baliza_tic(&b, 100, 1));

	/* SMART */
	c = cfg(BCN_SMART, 0); c.perfil = SB_COCHE; baliza_inicio(&b, &c, 1);
	for (int j = 0; j < 20; j++) gps_seg(t++, 100, 90);
	V(baliza_tic(&b, 1000, 1)); baliza_hecha(&b);
	for (i = 0; i < 2000; i++) { gps_seg(t++, 100, 90); if (baliza_tic(&b, 1000, 1)) break; }
	V(i + 1 == 90); baliza_hecha(&b);
	for (i = 0; i < 2000; i++) { gps_seg(t++, 50, 90); if (baliza_tic(&b, 1000, 1)) break; }
	V(i + 1 >= 179 && i + 1 <= 184); baliza_hecha(&b);
	for (i = 0; i < 100; i++) { gps_seg(t++, 50, 90 + 40); if (baliza_tic(&b, 1000, 1)) break; }     /* 25 + 240 / 31 = 32,7 grados */
	V(i + 1 == 15); baliza_hecha(&b);
	for (i = 0; i < 100; i++) { gps_seg(t++, 50, 130 + 30); if (baliza_tic(&b, 1000, 1)) break; }
	V(i == 100);
	for (int j = 0; j < 5; j++) gps_seg(t++, 50, 350);
	baliza_hecha(&b);
	for (i = 0; i < 100; i++) { gps_seg(t++, 50, 10); if (baliza_tic(&b, 1000, 1)) break; }          /* de 350 a 10 son 20, no 340 */
	V(i == 100);

	/* TURNO: siempre al mismo segundo, también al pasar la medianoche */
	V(baliza_intervalo(600) == 600 && baliza_intervalo(700) == 720 && baliza_intervalo(0) == 60 && baliza_intervalo(9999) == 3600);
	for (int s = 0; s < 4000; s++) { const int q = baliza_intervalo((uint16_t)s); V(q >= 60 && 3600 % q == 0); }
	c = cfg(BCN_TURNO, 600);
	const int mio = baliza_turno(&c);
	V(mio == baliza_turno(&c)); c.ssid = 9; V(baliza_turno(&c) != mio); c.ssid = 7;
	for (t = 23 * 3600; t < 23 * 3600 + 5; t++) gps_seg(t, 0, 0);
	baliza_inicio(&b, &c, 1);
	int veces = 0;
	for (i = 0; i < 7200; i++) { gps_seg(t, 0, 0); if (baliza_tic(&b, 1000, 1)) { baliza_hecha(&b); veces++; V(reloj() % 600 == mio); } t++; }
	V(veces == 12);
	c.turno_s = 0; baliza_inicio(&b, &c, 1); veces = 0;
	for (i = 0; i < 3600; i++) { gps_seg(t, 0, 0); if (baliza_tic(&b, 1000, 1)) { baliza_hecha(&b); veces++; V(reloj() % 600 == 0); } t++; }
	V(veces == 6);
	/* el GPS atrasa el reloj 3 s justo tras el turno: no se repite */
	while (t % 600 != 598) gps_seg(t++, 0, 0);
	veces = 0; baliza_inicio(&b, &c, 1); baliza_tic(&b, 1000, 1);
	for (i = 0; i < 14; i++) { gps_seg(t++, 0, 0); if (baliza_tic(&b, 1000, 1)) { baliza_hecha(&b); veces++; } }
	t -= 13;
	for (i = 0; i < 60; i++) { gps_seg(t++, 0, 0); if (baliza_tic(&b, 1000, 1)) { baliza_hecha(&b); veces++; } }
	V(veces == 1);

	/* se pierde el GPS: la hora vale 80 s y luego no; ni marca ni turnos con una hora dudosa */
	gps_seg(t++, 0, 0);
	for (i = 0; i < 200 && baliza_hora_vale(); i++) gps_tick(1000);
	V(i >= 79 && i <= 81);
	c.a_mano = 1; c.lat_e5 = 3652966; c.lon_e5 = -629240; baliza_inicio(&b, &c, 1);
	V(baliza_espera(&b, 1) == BCN_SIN_HORA);
	c.modo = BCN_FIJA; baliza_inicio(&b, &c, 1); V(baliza_espera(&b, 1) == BCN_LISTA);
	k = baliza_trama(&b, f, sizeof f); V(aprs_parse(f, k, &p) && !p.ts && f[30] == '=');
	c.a_mano = 0; baliza_inicio(&b, &c, 1); V(baliza_espera(&b, 1) == BCN_SIN_GPS && !baliza_trama(&b, f, sizeof f));
}

/* ---- estaciones, mensajes y editor ---- */
static int oir(aprs_t *a, const char *tnc2)
{
	uint8_t f[340];
	const int k = ax25_from_tnc2(tnc2, f, sizeof f);
	V(k > 0);
	return aprs_oida(a, f, k);
}
static void llenar(aprs_t *a)           /* más de lo que cabe, de todo */
{
	static const char *const t[] = { "!3640.12N/00608.40W>210/045/A=000180En ruta", "=3643.30N\\00626.10W#Digi", "@251430z3627.60N/00612.30W_225/012g018t057r001h72b10182Estacion",
		">sin posicion", "!8959.99N/17959.99E-polo", ";OBJETO123*111111z3645.00N/00604.00WrT088", ":EA7JRS-7 :mensaje largo largo largo largo largo largo largo largo largo fin 7{%02d",
		":BLN1     :boletin", ":EA7JRS-7 :sinespaciossinespaciossinespaciossinespaciossinespacios1234567" };
	char l[200], z[160];
	for (int i = 0; i < 60; i++) {
		snprintf(z, sizeof z, t[i % 9], i);
		snprintf(l, sizeof l, "EA%dZZ%c-%d>APLJRT%s:%s", i % 10, 'A' + i % 26, i % 16, i % 3 ? ",EA1ABC-10*" : "", z);
		oir(a, l); a->s += 7;
	}
	V(!a->yo[0] || aprs_mensaje(a, "EA1ZZZ", "nuestro") || a->msj.n == N_MSJ);
	V(a->est.n == N_EST && (!a->yo[0] || a->msj.n > 0));
}
static void lista(void)
{
	static aprs_t a;
	const bcn_cfg_t c = cfg(BCN_OFF, 600);
	uint8_t ix[N_EST];
	aprs_inicio(&a, &c, 5);
	V(oir(&a, "EA1ABC-9>APLJRT,WIDE1-1:!3600.00N/00600.00W>090/036") == APRS_ESTACION);
	V(a.est.n == 1 && a.est.e[0].vel > 60 && a.est.e[0].rumbo == 90 && !a.est.e[0].via[0]);
	{	/* GPS en crudo: velocidad y rumbo de la sentencia, no calculados; y el hemisferio en minúsculas vale */
		static aprs_t g;
		aprs_inicio(&g, &c, 5);
		V(oir(&g, "EA1GPS>GPSLJ:$GPRMC,063909,A,3349.4302,N,11700.3721,W,43.022,89.3,291099,13.6,E*52") == APRS_ESTACION);
		V(g.est.n == 1 && g.est.e[0].vel == 80 && g.est.e[0].rumbo == 89 && !(g.est.e[0].fl & EST_CALC));
		V(oir(&g, "EA1GGA>GPSLJ:$GPGGA,102705,5157.9762,N,00029.3256,W,1,04,2.0,75.7,M,47.6,M,,*62") == APRS_ESTACION && g.est.e[est_busca(&g.est, "EA1GGA")].alt == 76);
		V(oir(&g, "EA1MIN>APRS:!3301.22n/11653.34w_wx") == APRS_ESTACION && g.est.e[est_busca(&g.est, "EA1MIN")].lat == 3302033 && g.est.e[est_busca(&g.est, "EA1MIN")].lon == -11688900);
	}
	a.s += 3; oir(&a, "EA1ABC-9>APLJRT,EA7ZZB-10*,WIDE1*:!3600.00N/00600.00W>090/036");
	V(a.est.e[0].veces == 1 && !a.est.e[0].via[0]);                 /* la repite un digipeater: sigue siendo directa */
	a.s += 60; oir(&a, "EA1ABC-9>APLJRT,EA7ZZB-10*,WIDE1*:!3600.00N/00600.00W>");
	V(a.est.e[0].veces == 2 && !strcmp(a.est.e[0].via, "EA7ZZB-10") && a.est.e[0].vel == 0 && a.est.e[0].fl & EST_CALC);
	a.s += 60; oir(&a, "EA1ABC-9>APLJRT:!3601.00N/00600.00W>");     /* 1 milla al norte en un minuto: 111 km/h */
	V(a.est.e[0].vel >= 109 && a.est.e[0].vel <= 113 && a.est.e[0].rumbo == 0 && a.est.e[0].fl & EST_CALC);
	a.s += 60; oir(&a, "EA1ABC-9>APLJRT:!4601.00N/00600.00W>"); V(a.est.e[0].vel == -1);
	/* un objeto con nombre de estación no la pisa, y borrarlo no la borra */
	oir(&a, "EA2ZZ>APRS:;EA1ABC-9 *111111z3500.00N/00500.00W>"); V(a.est.n == 2);
	V(est_busca(&a.est, "EA1ABC-9") == 0);
	oir(&a, "EA2ZZ>APRS:;EA1ABC-9 _111111z3500.00N/00500.00W>"); V(a.est.n == 1 && est_busca(&a.est, "EA1ABC-9") == 0);
	/* la nuestra no entra: dice quién la repite */
	V(oir(&a, "EA7JRS-7>APZ880,EA7ZZB-10*:!3600.00N/00600.00W[") == APRS_NADA && a.est.n == 1 && !strcmp(a.repetida_por, "EA7ZZB-10"));
	/* emergencia: avisa una vez y va la primera */
	oir(&a, "EA3ZZ-7>APRS:!3500.00N/00600.00W[");
	V(oir(&a, "EA4ZZ-9>APRS:!3400.00N/00600.00W>EMERGENCY!") == APRS_EMERGENCIA); a.s += 40;
	V(oir(&a, "EA4ZZ-9>APRS:!3400.00N/00600.00W>EMERGENCY!") == APRS_ESTACION);
	for (int o = 0; o < N_ORD; o++) { est_orden(&a.est, o, 1, 3500000, -600000, ix); V(!strcmp(a.est.e[ix[0]].call, "EA4ZZ-9")); }
	est_orden(&a.est, ORD_DIST, 1, 3500000, -600000, ix); V(!strcmp(a.est.e[ix[1]].call, "EA3ZZ-7"));
	est_orden(&a.est, ORD_CALL, 0, 0, 0, ix); V(!strcmp(a.est.e[ix[1]].call, "EA1ABC-9"));
	/* llena: se va la más antigua, nunca una fijada mientras haya otra */
	a.est.e[0].fl |= EST_FAV; const uint32_t antes = a.est.e[0].oida_s;
	llenar(&a);
	V(est_busca(&a.est, "EA1ABC-9") >= 0 && a.est.e[est_busca(&a.est, "EA1ABC-9")].oida_s == antes && est_busca(&a.est, "EA3ZZ-7") < 0);
	/* basura: ni fallos ni índices fuera */
	uint8_t f[AX25_MAX + 40]; uint32_t x = 9;
	for (int i = 0; i < 60000; i++) {
		int k = ax25_from_tnc2(i & 1 ? "EA1ABC-9>APLJRT,WIDE1-1:;OBJETO123*111111z3645.00N/00604.00WrT088" : "EA1ABC-9>APLJRT::EA7JRS-7 :hola{12}34", f, sizeof f);
		for (int j = 0; j < 4; j++) { x = x * 1103515245u + 12345u; f[(x >> 16) % (unsigned)k] = (uint8_t)(x >> 8); }
		if (i % 7 == 0) k = (int)((x >> 16) % (unsigned)k);
		aprs_oida(&a, f, k); a.s += x >> 30;
	}
	V(a.est.n <= N_EST && a.msj.n <= N_MSJ && a.msj.n_acuse <= 4);
}
/* Un minuto a minuto de lo que sale: cuenta las tramas que llevan ese texto y apunta los segundos */
static int salidas(aprs_t *a, int segundos, const char *texto, int *cuando, int max)
{
	uint8_t f[256]; char t[320];
	int k = 0;
	for (int i = 0; i < segundos; i++) {
		const int l = aprs_tic(a, 1000, 1, f, sizeof f);
		if (!l) continue;
		aprs_salio(a);
		V(ax25_to_tnc2(f, l, t, sizeof t));
		if (strstr(t, texto) && k < max) cuando[k++] = i;
	}
	return k;
}
static void correo(void)
{
	static aprs_t a;
	const bcn_cfg_t c = cfg(BCN_OFF, 600);
	uint8_t f[256]; char t[320], b[80];
	int q[8];
	aprs_inicio(&a, &c, 98);
	/* recibir: se enseña una vez y se confirma cada vez */
	V(oir(&a, "EA1ZZ>APRS::EA7JRS-7 :hola{01") == APRS_MENSAJE && a.msj.n == 1 && msj_sin_leer(&a.msj, 0) == 1);
	V(aprs_tic(&a, 10, 0, f, sizeof f) == 0);                       /* TX cerrada: nada */
	V(salidas(&a, 10, "::EA1ZZ    :ack01", q, 8) == 1);
	oir(&a, "EA1ZZ>APRS,EA7ZZB-10*::EA7JRS-7 :hola{01"); V(a.msj.n == 1 && salidas(&a, 10, ":ack01", q, 8) == 1);
	V(oir(&a, "EA1ZZ>APRS::EA7JRS-7 :otra cosa{01") == APRS_MENSAJE);       /* mismo número y otro texto: reinició su equipo */
	V(oir(&a, "EA1ZZ>APRS::EA7JRS-9 :no es para mi{02") != APRS_MENSAJE && a.msj.n_acuse == 1);
	V(oir(&a, "EA1ZZ>APRS::EA7JRS   :no es para mi{02") != APRS_MENSAJE);
	V(oir(&a, "EA1ZZ>APRS::EA7JRS-7 :llaves {raras} aqui") == APRS_MENSAJE && a.msj.n_acuse == 1);
	a.s += 90; aprs_tic(&a, 1, 0, f, sizeof f); V(a.msj.n_acuse == 0);       /* un acuse atrasado no se manda */
	/* grupos: nunca se confirman, y la misma línea una vez cada media hora */
	V(oir(&a, "EA1ZZ>APRS::BLN1     :aviso") == APRS_MENSAJE && oir(&a, "EA1ZZ>APRS::BLN1     :aviso") != APRS_MENSAJE && a.msj.n_acuse == 0);
	a.s += 1801; V(oir(&a, "EA1ZZ>APRS::BLN1     :aviso") == APRS_MENSAJE);
	msj_leido(&a.msj, "BLN1"); V(msj_sin_leer(&a.msj, "BLN1") == 0 && msj_sin_leer(&a.msj, 0) == 3);
	/* enviar: cinco veces, y se da por perdido a los 23 min y medio */
	V(aprs_mensaje(&a, "ea1zz-5", "prueba"));
	mensaje_t *m = &a.msj.m[a.msj.n - 1];
	V(!strcmp(m->con, "EA1ZZ-5") && m->estado == MSJ_ESPERA && !strcmp(m->id, "99"));
	for (int i = 0; i < 300; i++) V(!aprs_tic(&a, 1000, 0, f, sizeof f)); /* con la TX cerrada espera, y no gasta intentos */
	V(m->estado == MSJ_ESPERA && m->envios == 0);
	V(salidas(&a, 1500, ":prueba{99", q, 8) == 5);
	V(q[1] - q[0] == 30 && q[2] - q[1] == 60 && q[3] - q[2] == 120 && q[4] - q[3] == 300 && m->estado == MSJ_SIN_ACUSE);
	oir(&a, "EA1ZZ-5>APRS::EA7JRS-7 :ack99"); V(m->estado == MSJ_CONFIRMADO);        /* aunque llegue tarde */
	V(!msj_otra_vez(&a.msj, a.msj.n - 1, a.s));
	V(aprs_mensaje(&a, "EA1ZZ-5", "dos")); m = &a.msj.m[a.msj.n - 1]; V(!strcmp(m->id, "01"));
	oir(&a, "EA1ZZ-5>APRS::EA7JRS-7 :ack01"); V(m->estado == MSJ_ESPERA);           /* no ha salido: ese acuse no es suyo */
	V(salidas(&a, 5, ":dos{01", q, 8) == 1); oir(&a, "EA2ZZ>APRS::EA7JRS-7 :ack01"); V(m->estado == MSJ_ENVIADO);
	oir(&a, "EA1ZZ-5>APRS::EA7JRS-7 :recibido{77}01"); V(m->estado == MSJ_CONFIRMADO);       /* acuse dentro de la respuesta */
	V(aprs_mensaje(&a, "EA1ZZ-5", "tres")); m = &a.msj.m[a.msj.n - 1]; salidas(&a, 5, "tres", q, 8);
	oir(&a, "EA1ZZ-5>APRS::EA7JRS-7 :rej02"); V(m->estado == MSJ_RECHAZADO);
	V(msj_otra_vez(&a.msj, (int)(m - a.msj.m), a.s) && !strcmp(m->id, "03")); msj_para(&a.msj, (int)(m - a.msj.m));
	V(salidas(&a, 1500, "tres", q, 8) == 0 && m->estado == MSJ_PARADO);
	V(aprs_mensaje(&a, "BLN2", "a todos") && salidas(&a, 1500, ":BLN2     :a todos", q, 8) == 1 && a.msj.m[a.msj.n - 1].estado == MSJ_A_GRUPO);
	/* lo que no vale */
	memset(b, 'a', 68); b[68] = 0; V(!aprs_mensaje(&a, "EA1ZZ", b)); b[67] = 0; V(aprs_mensaje(&a, "EA1ZZ", b));
	V(!aprs_mensaje(&a, "EA1ZZ", "") && !aprs_mensaje(&a, "EA1ZZ", "a{b") && !aprs_mensaje(&a, "", "a") && !aprs_mensaje(&a, "EA1ZZ-99", "a") && !aprs_mensaje(&a, "EA7JRS-7", "a"));
	msj_borra(&a.msj, "EA1ZZ"); for (int i = 0; i < a.msj.n; i++) V(strcmp(a.msj.m[i].con, "EA1ZZ"));
	/* llega uno mientras sale otro: el hecho se apunta al que era, aunque cambien de sitio */
	aprs_inicio(&a, &c, 0);
	for (int i = 0; i < N_MSJ - 1; i++) { snprintf(t, sizeof t, "EA1ZZ>APRS::EA7JRS-7 :m%d", i); oir(&a, t); }
	V(aprs_mensaje(&a, "EA3ZZ", "sale")); V(aprs_tic(&a, 1000, 1, f, sizeof f) > 0);
	oir(&a, "EA1ZZ>APRS::EA7JRS-7 :empuja"); aprs_salio(&a);
	V(a.msj.n == N_MSJ && a.msj.m[N_MSJ - 2].estado == MSJ_ENVIADO && a.msj.m[N_MSJ - 1].estado == MSJ_RECIBIDO);
	/* llena de los nuestros por salir: el siguiente se rechaza, no se pierde uno callando */
	aprs_inicio(&a, &c, 0);
	for (int i = 0; i < N_MSJ; i++) V(aprs_mensaje(&a, "EA3ZZ", "x"));
	V(!aprs_mensaje(&a, "EA3ZZ", "x"));
	/* canal ocupado: no gasta intento, y vuelve entre 1 y 5 s después */
	aprs_inicio(&a, &c, 0); aprs_mensaje(&a, "EA3ZZ", "x"); V(aprs_tic(&a, 1000, 1, f, sizeof f) > 0); aprs_ocupado(&a);
	int i = 0; while (!aprs_tic(&a, 100, 1, f, sizeof f) && i < 100) i++;
	V(i >= 9 && i <= 50 && a.msj.m[0].envios == 0);
	/* el acuse y el mensaje van antes que la baliza, y la baliza no se pierde */
	bcn_cfg_t d = cfg(BCN_FIJA, 600); d.a_mano = 1; d.lat_e5 = 3652966; d.lon_e5 = -629240;
	aprs_inicio(&a, &d, 0); aprs_mensaje(&a, "EA3ZZ", "x"); oir(&a, "EA1ZZ>APRS::EA7JRS-7 :hola{05");
	static const char *const orden[3] = { ":ack05", ":x{", "3631.78N" };
	for (int j = 0; j < 3; j++) {
		int l = 0; for (i = 0; i < 100 && !l; i++) l = aprs_tic(&a, 100, 1, f, sizeof f);
		ax25_to_tnc2(f, l, t, sizeof t); V(l && strstr(t, orden[j]));
		if (j == 2) { aprs_ocupado(&a); for (l = 0, i = 0; i < 100 && !l; i++) l = aprs_tic(&a, 100, 1, f, sizeof f); V(l > 0); }
		aprs_salio(&a);
	}
	V(a.bcn.enviadas == 1);
	/* por turnos, el canal ocupado retrasa la baliza y no la pierde: el turno no vuelve en diez minutos */
	bcn_cfg_t g = cfg(BCN_TURNO, 600); g.turno_s = 30;
	int s = 3600; gps_seg(s++, 0, 0);
	aprs_inicio(&a, &g, 0);
	int sale = -1;
	for (; s < 3660; s++) { gps_seg(s, 0, 0); if (aprs_tic(&a, 1000, 1, f, sizeof f)) { if (sale < 0) { sale = reloj() % 600; aprs_ocupado(&a); } else { aprs_salio(&a); break; } } }
	V(sale == 30 && a.bcn.enviadas == 1 && reloj() % 600 > 30 && reloj() % 600 <= 36);
}
static void teclado(void)
{
	editor_t e;
	editor_inicio(&e, 5, "");
	editor_tecla(&e, '2'); editor_tecla(&e, '2'); V(!strcmp(e.t, "B"));
	editor_tic(&e, 1000); editor_tecla(&e, '2'); V(!strcmp(e.t, "BA"));
	for (int i = 0; i < 4; i++) editor_tecla(&e, '2');
	V(!strcmp(e.t, "BA"));                                          /* da la vuelta */
	editor_tecla(&e, '*'); editor_tecla(&e, '7'); editor_tecla(&e, '7'); V(!strcmp(e.t, "BAq"));
	editor_tecla(&e, '*'); editor_tecla(&e, '7'); editor_tecla(&e, '7'); editor_tecla(&e, '7'); V(!strcmp(e.t, "BAq77"));
	for (int i = 0; i < 9; i++) editor_tecla(&e, '<');
	V(e.n == 0 && !e.t[0]);
	for (int k = 0; k < 10; k++) for (const char *s = editor_letras(k); *s; s++) { const char z[2] = { *s, 0 }; V(msj_texto_vale(z)); }
}

/* ---- pantalla: lo que se envía por partes ha de ser lo mismo que pintarla entera, con lo que sea ---- */
static color_t A[ALTO][ANCHO], B[ALTO][ANCHO];
static void a_ram(int x, int y, int w, int h, const color_t *p, int salto, void *ctx)
{
	color_t (*d)[ANCHO] = ctx;
	for (int j = 0; j < h; j++) memcpy(&d[y + j][x], p + j * salto, (size_t)w * sizeof *p);
}
static void pantallas(void)
{
	static refresco_t r, r2;
	static vfo_t v; static aprs_t b; static vista_t w;
	bcn_cfg_t c = cfg(BCN_TURNO, 600);
	strcpy(c.comentario, "123456789012345678901234567890123456789012");
	vfo_inicio(&v, 0, 0); aprs_inicio(&b, &c, 1); llenar(&b);
	static editor_t ed; editor_inicio(&ed, MSJ_LARGO, "");
	static ajustes_t aj; static altura_t al; static rastro_t ra; ajustes_fabrica(&aj); altura_inicio(&al);
	w.vfo = &v; w.aprs = &b; w.ed = &ed; w.aj = &aj; w.alt = &al; w.rastro = &ra;
	static alertas_t qa; static escucha_t qe; static busca_t qb; static pasos_t qp; static same_oida_t qs[N_SAME]; w.al = &qa; w.esc = &qe; w.bus = &qb; w.pas = &qp; w.same = qs;
	static barrido_t qr; barrido_abre(&qr, 145500000u, 0, 0); w.bar = &qr;
	static fm_radio_t qf; w.fm = &qf;
	uint32_t x = 7;
	for (int i = 0; i < 700; i++) {
		x = x * 1103515245u + 12345u;
		const unsigned a = x >> 12;
		w.cual = (uint8_t)(a % N_PANTALLAS); w.tema = (uint8_t)(a >> 3) % N_TEMAS; w.dbm = -(int)(a >> 5) % 160; w.bateria = (uint8_t)((a >> 7) % 101);
		w.diag = (diag_t){ (uint8_t)(a & 1), (uint8_t)(a % 3), (uint8_t)a, (uint8_t)(a >> 3), (uint8_t)(a >> 5), (uint8_t)(a % 10), (int16_t)a, (int16_t)(a >> 2), (int16_t)(a >> 4), (uint8_t)a, (uint8_t)(a >> 1 & 1), (uint8_t)(a >> 2 & 1), (uint8_t)(a >> 3 & 1), (uint8_t)(a >> 4 & 3), (uint8_t)(a >> 6 & 1), (int16_t)(a >> 1), (uint16_t)a, (uint8_t)(a >> 7 & 1), (int16_t)(a >> 3), (int16_t)(a >> 2), x };
		{ uint32_t hz; for (int k = 0; k < BAR_N && barrido_pide(&qr, &hz); k++) barrido_nivel(&qr, hz, 60 - (int)((a >> (k % 9)) % 270)); }
		qf.lista = a >> 7 & 1; qf.sel = (uint8_t)(a % 12); qf.busca = (int8_t)(a >> 8 & 1); qf.n_tec = (uint8_t)(a % 5); memcpy(qf.tec, "1045", 5); qf.tec[qf.n_tec] = 0; aj.fm_mem[a % FM_MEMORIAS] = (uint16_t)(a % 3 ? 875 + a % 200 : 0);
		qr.marca = (uint8_t)(a % BAR_N); qr.ref = (int8_t)(a % 3 ? -1 : (int)(a >> 4) % BAR_N); qr.fija = a >> 2 & 1; qr.max = a >> 3 & 1; qr.oye = a >> 5 & 1; qr.pausa = a >> 6 & 1; qr.vano = (uint8_t)(a % BAR_VANOS);
		w.tx_abierta = a >> 9 & 1; w.rumbo_arriba = a >> 10 & 1; w.huso = (int8_t)((int)(a % 27) - 12);
		w.destino.hay = 1; w.destino.lat_e5 = (int32_t)(a % 17000) * 1000 - 8500000; w.destino.lon_e5 = (int32_t)(a % 35000) * 1000 - 17500000; strcpy(w.destino.nombre, "EA7RCC-10");
		if (i % 3) gps_seg((int)(a % 86400), a % 300, a % 360); else gps_tick(a % 400000);
		vfo_tecla(&v, "0123456789.<EX"[a % 14]); vfo_banda(&v, 1); b.bcn.cfg.modo = (uint8_t)(a >> 4) % N_BCN;
		w.sel = (uint8_t)(a % 40); w.orden = (uint8_t)(a >> 2) % N_ORD; w.boton = (uint8_t)(a >> 6) % 3; w.con_obj = a >> 11 & 1;
		if (a & 64) strcpy(w.con, b.est.e[a % b.est.n].call); else strcpy(w.con, b.msj.m[a % b.msj.n].con);
		editor_tecla(&ed, "0123456789*<"[a % 12]); b.s += a % 5000;
		altura_tic(&al, 3000 + a % 8000); rastro_tic(&ra); w.alcance = (uint8_t)(a >> 4) % 10; aj.mob = a % 9 == 0; w.mob_s = a & 1 ? b.s : 0; w.fpag = (uint8_t)(a >> 5) % 4; w.asigna = a % 5 ? 0 : (uint8_t)(a % N_FN); w.grupo = (uint8_t)(a >> 6) % N_GRUPOS; w.edita = a >> 8 & 1;
		w.busca[0] = (char)(a & 1 ? '2' + a % 8 : 0); w.busca[1] = 0; w.bloqueo = a >> 7 & 1; w.solo_wx = a >> 9 & 1; w.desliza = (uint8_t)(a % 6);
		for (int q = 0; q < 4; q++) aj.programa[q] = (uint8_t)((a >> q) % N_FN);
		strcpy(w.aviso, a % 7 ? "" : "NOT READY YET"); w.pregunta = a % 14 == 0; w.titulo = a & 32 ? "Callsign" : 0;
		refrescar(&r, pantalla, &w, a_ram, A);
		r2.valida = 0; V(refrescar(&r2, pantalla, &w, a_ram, B) == ANCHO * ALTO * 2);
		V(!memcmp(A, B, sizeof A)); V(refrescar(&r, pantalla, &w, a_ram, A) == 0);
	}
}

/* ---- teclas ---- */
static int cuenta(teclas_t *t, uint32_t ap, int ms, int gesto)  /* cuántos gestos de esa clase en ese tiempo, leyendo cada 10 ms */
{
	int k = 0;
	for (int i = 0; i < ms; i += 10) if (teclas_lee(t, ap, 10).gesto == gesto) k++;
	return k;
}
static void botonera(void)
{
	teclas_t t;
	const uint32_t cinco = 1u << T_5, sube = 1u << T_SUBE;
	teclas_inicio(&t);
	V(cuenta(&t, cinco, 2000, G_LARGA) == 0 && cuenta(&t, 0, 100, G_CORTA) == 0);           /* apretada al encender: no cuenta */
	V(cuenta(&t, cinco, 100, G_CORTA) == 0 && cuenta(&t, 0, 100, G_CORTA) == 1);
	for (int i = 0; i < 20; i++) V(teclas_lee(&t, i & 1 ? cinco : 0, 10).gesto == G_NADA);  /* rebotes */
	V(cuenta(&t, 0, 100, G_CORTA) == 0);
	V(cuenta(&t, cinco, 1500, G_LARGA) == 1 && cuenta(&t, 0, 100, G_CORTA) == 0);           /* larga una vez, y al soltar nada */
	V(cuenta(&t, sube, 200, G_PASO) == 1 && cuenta(&t, 0, 100, G_CORTA) == 0);
	V(cuenta(&t, sube, 1400, G_PASO) >= 8); V(cuenta(&t, sube, 3000, G_PASO) > 40); cuenta(&t, 0, 100, 0);
	V(cuenta(&t, cinco | sube, 1500, G_LARGA) == 0 && cuenta(&t, cinco, 1500, G_LARGA) == 0);        /* dos a la vez: hasta soltar todo */
	V(cuenta(&t, 0, 100, G_CORTA) == 0 && cuenta(&t, cinco, 100, G_CORTA) == 0 && cuenta(&t, 0, 100, G_CORTA) == 1);
	V(cuenta(&t, sube, 200000, G_PASO) > 4500); cuenta(&t, 0, 100, 0);
	V(cuenta(&t, sube, 3000, G_LARGA) == 1); cuenta(&t, 0, 100, 0);       /* ▲ mantenida: una larga (SCAN), además de repetir */
}
static void configuracion(void)
{
	static ajustes_t a, b;
	uint8_t ix[64];
	char o[48];
	vfo_t f;
	vfo_inicio(&f, 0, 0);
	canal_t *c = vfo_ahora(&f);
	ajustes_fabrica(&a); V(ajustes_buenos(&a));
	b = a; b.tema = 1; V(!ajustes_buenos(&b)); ajustes_sella(&b); V(ajustes_buenos(&b)); b.version++; ajustes_sella(&b); V(!ajustes_buenos(&b));
	memset(&b, 0xFF, sizeof b); V(!ajustes_buenos(&b)); memset(&b, 0, sizeof b); V(!ajustes_buenos(&b));
	int total = 0;
	for (int g = 0; g < N_GRUPOS; g++) {
		const int k = aj_en_grupo(g, ix, 64);
		total += k;
		V(!g || strcasecmp(aj_grupo[g - 1], aj_grupo[g]) < 0);
		for (int i = 1; i < k; i++) V(strcasecmp(ajuste[ix[i - 1]].nombre, ajuste[ix[i]].nombre) < 0);   /* por orden alfabético */
	}
	V(total == n_ajustes);
	/* cada valor de cada ajuste se pone, se lee igual y se puede escribir en la pantalla */
	for (int i = 0; i < n_ajustes; i++) {
		const ajuste_t *j = &ajuste[i];
		if (j->tipo == AJ_TEXTO || j->tipo == AJ_ACCION) continue;
		const int antes = aj_lee(&a, c, j->id);
		for (int v = j->min; v <= j->max; v++) {
			aj_pon(&a, c, j->id, v); V(aj_lee(&a, c, j->id) == v);
			aj_valor(&a, c, j, o, sizeof o); V(o[0]);
			aj_pon(&a, c, j->id, j->max + 1); aj_pon(&a, c, j->id, j->min - 1); V(aj_lee(&a, c, j->id) == v);
		}
		aj_pon(&a, c, j->id, antes);
	}
	for (int p = 0; p < 4; p++) for (int i = 0; i < 12; i++) V(fn_pagina[p][i] < N_FN);
	V(aj_busca("", ix, 64) == 0 && aj_busca("999999", ix, 64) == 0);
	V(aj_busca("8436", ix, 64) == 1 && !strcmp(ajuste[ix[0]].nombre, "Theme"));
	V(aj_busca("284366", ix, 64) == 0);
	const int k = aj_busca("2322", ix, 64);         /* "beac": las tres de la baliza */
	V(k == 3); V(aj_busca("25", ix, 64) >= 2);      /* "al": Altitude, Alarm */
	V(aj_busca("539", ix, 64) >= 10);               /* "key" también por el grupo */
}

/* ---- el mando ---- */
static mando_t M;
static void pulsa(const char *s)        /* como en el simulador */
{
	static const char k[] = "0123456789*#OudBxya";
	for (; *s; s++) {
		int g = G_CORTA;
		if (*s == ' ') { mando_tic(&M, 1100, 0, 0); continue; }
		if (*s == '!') { g = G_LARGA; s++; }
		if (*s == 'u' || *s == 'd') g = G_PASO;
		mando_tecla(&M, (pulsa_t){ (uint8_t)(strchr(k, *s) - k), (uint8_t)g });
	}
}
#define EN(p) V(M.v.cual == (p))
static void manejo(void)
{
	static const memoria_t mem[] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } } };
	uint8_t f[256];
	char t[320];
	gps_seg(50000, 0, 0);
	mando_inicio(&M, 0, mem, 1, 0);
	EN(P_OPERACION); V(M.aj.bcn.modo == BCN_OFF && !M.aprs.yo[0]);
	/* Operación: sintonía, teclado, A/B, modo y memorias */
	pulsa("u"); V(vfo_ahora(&M.vfo)->hz == 145512500); pulsa("145600"); V(vfo_ahora(&M.vfo)->hz == 145600000);
	pulsa("7#1O"); V(vfo_ahora(&M.vfo)->hz == 7100000); pulsa("700O"); V(M.v.aviso[0]); pulsa("14**"); V(vfo_ahora(&M.vfo)->hz == 7100000 && M.vfo.activo == 0);
	pulsa("B"); V(M.vfo.activo == 1); pulsa("*"); V(vfo_ahora(&M.vfo)->modo == M_AM); pulsa("#"); V(M.vfo.l[1].mr); pulsa("#B"); V(!M.vfo.l[1].mr && M.vfo.activo == 0);
	/* menú F: el número es la función, y se vuelve a donde se estaba */
	pulsa("O"); EN(P_FMENU); pulsa("5"); EN(P_BALIZA); pulsa("B"); EN(P_OPERACION); pulsa("Od2"); EN(P_OPERACION); V(vfo_ahora(&M.vfo)->hz != 7100000);
	pulsa("O8"); V(!strcmp(M.v.aviso, "NOT READY YET")); EN(P_FMENU); pulsa("B"); EN(P_OPERACION);
	pulsa("Odd1##"); EN(P_ALTURA); pulsa("####"); EN(P_ALTURA); pulsa("*"); EN(P_GPS); pulsa("!B"); EN(P_OPERACION);
	/* asignar una tecla */
	pulsa("Oddd!34"); V(M.aj.programa[3] == FN_THEME); pulsa("B!4"); V(M.v.tema == TEMA_CLARO && M.guardar); pulsa("!4!4"); V(M.v.tema == TEMA_OSCURO);
	pulsa("O!7B"); V(M.aj.programa[0] == FN_BCN); EN(P_FMENU); pulsa("B"); EN(P_OPERACION);
	/* DIAG: del menú F, sin guardias, y BACK vuelve */
	mando_funcion(&M, FN_DIAG); EN(P_DIAG); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == vfo_ahora(&M.vfo)->hz); pulsa("B"); EN(P_OPERACION);
	/* el indicativo por el teclado: EA7JRS */
	pulsa("O0dddddO"); EN(P_ESCRIBIR); pulsa("33 2#"); pulsa("#7#"); V(!strcmp(M.ed.t, "EA7")); pulsa("5 777 7777 "); V(!strcmp(M.ed.t, "EA7JRS"));
	pulsa("O"); EN(P_GRUPO); V(M.v.sel == 5 && !strcmp(M.aj.bcn.indicativo, "EA7JRS") && !strcmp(M.aprs.yo, "EA7JRS-7") && ajustes_buenos(&M.aj));
	pulsa("O!*2 2 2 O"); EN(P_ESCRIBIR); V(M.v.aviso[0]); pulsa(" B"); EN(P_GRUPO); V(!strcmp(M.aj.bcn.indicativo, "EA7JRS"));
	/* cambiar un valor: BACK lo deja como estaba, OK lo guarda */
	pulsa("uO"); V(M.v.edita); pulsa("uB"); V(!M.v.edita && M.aj.bcn.modo == BCN_OFF); EN(P_GRUPO); pulsa("OuO"); V(M.aj.bcn.modo == BCN_FIJA && M.aprs.bcn.cfg.modo == BCN_FIJA);
	pulsa("O!B"); EN(P_OPERACION); V(M.aj.bcn.modo == BCN_FIJA);
	pulsa("!O8436Ou"); V(M.v.tema == TEMA_CLARO); pulsa("!B"); V(M.v.tema == TEMA_OSCURO && ajustes_buenos(&M.aj));  /* salir a medias no cambia nada */
	/* escribir un mensaje a alguien, con la TX cerrada */
	pulsa("O6"); EN(P_ESCRIBIR); pulsa("33 2 ###"); pulsa("##1#"); pulsa("9999 9999 "); V(!strcmp(M.ed.t, "EA1ZZ")); pulsa("O"); V(!M.v.titulo && !strcmp(M.v.con, "EA1ZZ"));
	pulsa("uuO"); EN(P_ESCRIBIR); pulsa("666 55 O"); EN(P_CHARLA); V(M.aprs.msj.n == 1 && !strcmp(M.aprs.msj.m[0].texto, "OK") && !strcmp(M.v.con, "EA1ZZ"));
	pulsa("B"); EN(P_OPERACION);
	for (int i = 0; i < 100; i++) V(!mando_tic(&M, 1000, f, sizeof f));
	pulsa("!2O"); EN(P_CHARLA); pulsa("#O"); EN(P_RAPIDOS); pulsa("5"); EN(P_ESCRIBIR); V(!strcmp(M.ed.t, "73")); pulsa("O"); EN(P_CHARLA); V(M.aprs.msj.n == 2);
	pulsa("*O"); V(M.aprs.msj.m[1].estado == MSJ_PARADO); pulsa("B"); EN(P_MENSAJES); pulsa("*O"); V(M.v.pregunta); pulsa("5B"); V(!M.v.pregunta && M.aprs.msj.n == 2); pulsa("OO"); V(M.aprs.msj.n == 0);
	/* bloqueo: solo lo quita mantener * */
	pulsa("!B!*145500uO!O!B"); V(M.v.bloqueo); EN(P_OPERACION); pulsa("!*"); V(!M.v.bloqueo);
	/* PTT y BCN con la TX cerrada: avisan y no sale nada */
	mando_ptt(&M); V(!strcmp(M.v.aviso, "TX LOCKED")); gps_seg(50100, 0, 0); pulsa("!1"); V(!strcmp(M.v.aviso, "TX LOCKED")); V(!mando_tic(&M, 1000, f, sizeof f));
	/* abierta, BCN sale en el momento aunque la automática esté apagada, y una sola vez */
	M.aj.bcn.modo = BCN_OFF; ajustes_sella(&M.aj); aprs_config(&M.aprs, &M.aj.bcn); M.v.tx_abierta = 1;
	/* ...pero no en un canal de voz: el plan de la región no pone datos ahí, y se dice */
	{ const canal_t antes = *vfo_ahora(&M.vfo); V(vfo_poner(&M.vfo, 145500000u) && vfo_modo_poner(&M.vfo, M_FM)); M.v.aviso[0] = 0;
	  V(tx_permiso(145500000u, 12000, TX_DATOS) == TX_SEGMENTO); pulsa("!1"); V(!strcmp(M.v.aviso, "NO DATA HERE")); V(!mando_tic(&M, 1000, f, sizeof f)); *vfo_ahora(&M.vfo) = antes; }
	V(vfo_poner(&M.vfo, 144800000u)); M.v.aviso[0] = 0; M.aviso_ms = 0;
	pulsa("!1"); int k = mando_tic(&M, 1000, f, sizeof f); V(k > 0); aprs_salio(&M.aprs); V(ax25_to_tnc2(f, k, t, sizeof t) && strstr(t, "EA7JRS-7>APZ880") && strstr(t, "3631.78N"));
	for (int i = 0; i < 1000; i++) { gps_seg(50101 + i, 0, 0); V(!mando_tic(&M, 1000, f, sizeof f)); }
	M.v.tx_abierta = 0;
	/* estaciones: ficha, ir a, y el destino se mueve con ella */
	k = ax25_from_tnc2("EA1ZZ-9>APRS:!3640.00N/00608.00W>", f, sizeof f); mando_oida(&M, f, k);
	pulsa("!3O"); EN(P_FICHA); pulsa("O"); EN(P_BRUJULA); V(M.v.destino.hay && !strcmp(M.v.destino.nombre, "EA1ZZ-9")); const int32_t la = M.v.destino.lat_e5;
	k = ax25_from_tnc2("EA1ZZ-9>APRS:!3641.00N/00608.00W>", f, sizeof f); mando_tic(&M, 60000, 0, 0); mando_oida(&M, f, k); mando_tic(&M, 100, 0, 0); V(M.v.destino.lat_e5 > la + 1000);
	pulsa("B"); EN(P_FICHA); pulsa("*O"); V(M.aprs.est.e[0].fl & EST_FAV); pulsa("BB"); EN(P_OPERACION);
	/* ajustes de fábrica: pregunta antes */
	pulsa("!OuuOdO"); V(M.v.pregunta); pulsa("B"); V(M.aj.bcn.indicativo[0]); pulsa("OO"); V(!M.aj.bcn.indicativo[0] && !M.aprs.yo[0]);
	/* lo guardado vuelve; lo dañado, no */
	static ajustes_t g; g = M.aj; g.tema = 2; ajustes_sella(&g); mando_inicio(&M, &g, 0, 0, 1); V(M.v.tema == 2); g.suma++; mando_inicio(&M, &g, 0, 0, 1); V(M.v.tema == 0);
	/* dedos de niño: cien mil pulsaciones al azar sin que nada se salga de sitio, y sin una sola trama con la TX cerrada */
	static refresco_t r;
	uint32_t x = 5; int salen = 0, malas = 0;
	mando_inicio(&M, 0, mem, 1, 9); llenar(&M.aprs);
	for (int i = 0; i < 100000; i++) {
		x = x * 1103515245u + 12345u;
		const unsigned a = x >> 14;
		const int tk = (int)(a % N_TECLAS);
		mando_tecla(&M, (pulsa_t){ (uint8_t)tk, (uint8_t)(tk == T_SUBE || tk == T_BAJA ? G_PASO : a % 11 ? G_CORTA : G_LARGA) });
		if (mando_tic(&M, a % 3000, f, sizeof f)) salen++;
		if (i % 1000 == 0) { gps_seg((int)(a % 86400), a % 200, a % 360); llenar(&M.aprs); }
		if (i % 60 == 0) refrescar(&r, pantalla, &M.v, a_ram, A);
		if (M.v.cual >= N_PANTALLAS || M.n_hist > 8 || M.v.grupo >= N_GRUPOS || !modo_vale(vfo_ahora(&M.vfo)->hz, (modo_t)vfo_ahora(&M.vfo)->modo)) malas++;
	}
	V(!salen && !malas);
	pulsa("B"); if (M.v.bloqueo) pulsa("!*"); if (M.v.pregunta) pulsa("B"); pulsa("!B"); EN(P_OPERACION);      /* mantener BACK siempre saca de donde sea */
}

/* ---- la flash, de mentira: solo pasa unos a ceros, y se le puede cortar la corriente a mitad de lo que sea ---- */
#define ZONA (GU_FIN - GU_BASE)
static uint8_t F[ZONA], F0[ZONA];
static int32_t vida = -1;               /* bytes que quedan antes del corte; -1 sin corte */
static int borrados[ZONA / GU_SECTOR], fuera_f, rotos[ZONA / GU_SECTOR];
static int f_lee(uint32_t d, void *b, uint32_t k) { if (d < GU_BASE || d + k > GU_FIN) { fuera_f++; return 0; } memcpy(b, F + d - GU_BASE, k); return 1; }
static int f_escribe(uint32_t d, const void *b, uint32_t k)
{
	const uint8_t *p = b;
	if (d < GU_BASE || d + k > GU_FIN || k > 256 || (d & 255) + k > 256) { fuera_f++; return 0; }
	for (uint32_t i = 0; i < k; i++) {
		if (vida == 0) return 0;
		if (vida > 0) vida--;
		if (!rotos[(d - GU_BASE) / GU_SECTOR]) F[d - GU_BASE + i] &= p[i];
	}
	return 1;
}
static int f_borra(uint32_t d)
{
	if (d < GU_BASE || d >= GU_FIN || d % GU_SECTOR) { fuera_f++; return 0; }
	const uint32_t s = (d - GU_BASE) / GU_SECTOR;
	if (vida == 0) return 0;
	if (vida > 0 && vida < 100) { memset(F + s * GU_SECTOR, 0xFF, 1000); memset(F + s * GU_SECTOR + 1000, 0x5A, 700); vida = 0; return 0; }       /* cortado: basura */
	if (vida > 0) vida -= 100;
	borrados[s]++;
	if (!rotos[s]) memset(F + s * GU_SECTOR, 0xFF, GU_SECTOR);
	return 1;
}
static const flash_t fl = { f_lee, f_escribe, f_borra };
static void guardado(void)
{
	static uint8_t a[4096], b[4096];
	const anillo_t *an[4] = { &gu_ajustes, &gu_vfo, &gu_mensajes, &gu_satelites };
	/* los anillos no se pisan ni se salen */
	for (int i = 0; i < 4; i++) { V(an[i]->base >= GU_BASE && an[i]->base + an[i]->sectores * GU_SECTOR <= GU_FIN && an[i]->base % GU_SECTOR == 0); if (i) V(an[i]->base >= an[i - 1]->base + an[i - 1]->sectores * GU_SECTOR); }
	V(gu_satelites.base + gu_satelites.sectores * GU_SECTOR <= GU_FIN - GU_SECTOR);       /* ni tocan la marca de nor.c */
	for (int i = 0; i < 4; i++) {
		const anillo_t *r = an[i];
		const int m = r->hueco - GU_CABECERA;
		memset(F, 0xFF, sizeof F); memset(borrados, 0, sizeof borrados); vida = -1;
		V(!guarda_lee(&fl, r, b, m));
		for (int k = 0; k < 700; k++) {         /* muchas vueltas: siempre vuelve lo último, y el desgaste se reparte */
			for (int j = 0; j < m; j++) a[j] = (uint8_t)(k * 7 + j);
			V(guarda_pon(&fl, r, a, m) && guarda_lee(&fl, r, b, m) && !memcmp(a, b, (size_t)m));
		}
		int mi = 1 << 30, ma = 0;
		for (uint32_t s = (r->base - GU_BASE) / GU_SECTOR, q = 0; q < r->sectores; q++) { if (borrados[s + q] < mi) mi = borrados[s + q]; if (borrados[s + q] > ma) ma = borrados[s + q]; }
		V(ma - mi <= 1); V(!guarda_lee(&fl, r, b, m - 1)); V(!guarda_pon(&fl, r, a, m + 1));
		/* cortar la corriente en cualquier punto: queda lo nuevo entero o lo viejo entero, y se puede seguir guardando */
		uint32_t x = 3; int viejo = 0, nuevo_ = 0, mal_ = 0;
		for (int k = 0; k < 3000; k++) {
			x = x * 1103515245u + 12345u;
			for (int j = 0; j < m; j++) a[j] = (uint8_t)(k + j * 3);
			memcpy(b, a, (size_t)m); static uint8_t ant[4096]; const int habia = guarda_lee(&fl, r, ant, m);
			vida = (int32_t)((x >> 8) % (unsigned)(m + 200)); guarda_pon(&fl, r, a, m); vida = -1;
			if (!guarda_lee(&fl, r, b, m)) { mal_++; continue; }
			if (!memcmp(a, b, (size_t)m)) nuevo_++; else if (habia && !memcmp(ant, b, (size_t)m)) viejo++; else mal_++;
		}
		V(!mal_ && viejo > 100 && nuevo_ > 5);
		/* un sector gastado: se salta */
		rotos[(r->base - GU_BASE) / GU_SECTOR + 1] = 1; memset(F + r->base - GU_BASE + GU_SECTOR, 0, GU_SECTOR);
		for (int k = 0; k < 300; k++) { a[0] = (uint8_t)k; V(guarda_pon(&fl, r, a, m) && guarda_lee(&fl, r, b, m) && b[0] == (uint8_t)k); }
		memset(rotos, 0, sizeof rotos);
	}
	/* basura de otro firmware: no se toma por nuestra */
	uint32_t x = 1;
	for (uint32_t i = 0; i < ZONA; i++) { x = x * 1103515245u + 12345u; F[i] = (uint8_t)(x >> 16); }
	V(!guarda_lee(&fl, &gu_ajustes, b, 200)); V(guarda_pon(&fl, &gu_ajustes, a, 200) && guarda_lee(&fl, &gu_ajustes, b, 200) && !memcmp(a, b, 200));
	V(!fuera_f);
}
static int mete(uint8_t *b, int i, const char *n_, const char *l1, const char *l2)
{
	uint8_t *r = b + 16 + 176 * i;
	memset(r, 0, 176); memcpy(r, n_, strlen(n_)); memcpy(r + 16, l1, 69); memcpy(r + 86, l2, 69);
	memcpy(b, "WXTL", 4); b[4] = (uint8_t)(i + 1); b[8] = 176;
	return 16 + 176 * (i + 1);
}
static void satelites(void)
{
	static const char iss1[] = "1 25544U 98067A   26339.00491399  .00008056  00000-0  15037-3 0  9996", iss2[] = "2 25544  51.6302 174.7198 0007324  96.2338 263.9486 15.49722988598233";
	static const char so1[] = "1 27607U 02058C   26338.94303169  .00001003  00000-0  13563-3 0  9999", so2[] = "2 27607  64.5525 320.5445 0066259 230.7916 128.7296 14.83382634289781";
	static uint8_t b[16 + 176 * 11];
	memset(F, 0xFF, sizeof F); satelites_inicio(&fl); V(nsats == 0);
	mete(b, 0, "ISS", iss1, iss2); int k = mete(b, 1, "SO-50", so1, so2);
	V(satelites_guarda(&fl, b, k) && nsats == 2 && !strcmp(satdefs[1].name, "SO-50") && satdefs[0].down == 437800000);      /* sin frecuencias en la lista: las del repetidor de la ISS, por su número de catálogo (WAVE-X+ 2.1.22) */
	satelites_inicio(&fl); V(nsats == 2);
	/* un paso sobre Cádiz: sale, sube y se pone, y el Doppler cambia de signo */
	const double jd = sats[0].epoch_jd;
	for (int i = 0; i < 4000 && passes[0].state != 2; i++) sats_step(jd, 36.5, -6.3, 1);
	const pass_t *p = &passes[0]; look_t x, y;
	V(p->state == 2 && p->rise_jd < p->max_jd && p->max_jd < p->set_jd && p->set_jd - p->rise_jd < 12. / 1440);
	look(&sats[0], p->rise_jd, 36.5, -6.3, .05, &x); look(&sats[0], p->set_jd, 36.5, -6.3, .05, &y);
	V(x.rate_kms < 0 && y.rate_kms > 0); const int du = (int)doppler(145800000, x.rate_kms, 0) - 145800000, db = (int)doppler(145800000, y.rate_kms, 0) - 145800000;
	V(du > 1500 && du < 3700 && db < -1500 && db > -3700); V((int)doppler(145990000, x.rate_kms, 1) < 145990000);
	/* lo dañado no entra y no borra lo que había */
	static uint8_t c[sizeof b];
	for (int i = 0; i < k; i++) {
		const int en = (i - 16) % 176;
		if (i >= 16 && !(((en >= 16 && en < 85) || (en >= 86 && en < 155)) && b[i] >= '0' && b[i] <= '9')) continue;      /* una cifra de las líneas, o la cabecera */
		if ((i >= 6 && i < 8) || (i > 8 && i < 16)) continue;          /* sin uso */
		memcpy(c, b, sizeof b); c[i] ^= 1; V(!satelites_guarda(&fl, c, k) && nsats == 2);
	}
	V(!satelites_guarda(&fl, b, k - 1)); V(!satelites_guarda(&fl, b, 0)); b[4] = 11; V(!satelites_guarda(&fl, b, 16 + 176 * 11));
	for (int i = 0; i < 10; i++) k = mete(b, i, "ISS", iss1, iss2);
	V(satelites_guarda(&fl, b, k) && nsats == 10 && !fuera_f);
}
static void deja_pasar(memoria_estado_t *e, int s, int puede) { for (int i = 0; i < s; i++) { mando_tic(&M, 1000, 0, 0); memoria_tic(e, &M, &fl, 1000, puede); } }
static void mapa_y_memoria(void)
{
	static const memoria_t mem[] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } } };
	static memoria_estado_t e;
	uint8_t f[256];
	memset(F, 0xFF, sizeof F);
	gps_seg(50000, 0, 0);
	memoria_arranca(&e, &M, &fl, mem, 1, 3);
	EN(P_OPERACION); V(!M.aj.bcn.indicativo[0]);
	deja_pasar(&e, 60, 1); memcpy(F0, F, sizeof F); V(F[0] == 0xFF);        /* sin cambios no se escribe nada */
	strcpy(M.aj.bcn.indicativo, "EA7JRS"); ajustes_sella(&M.aj); aprs_config(&M.aprs, &M.aj.bcn); M.guardar = 1;
	pulsa("145600"); V(aprs_mensaje(&M.aprs, "EA1ZZ", "hola"));
	deja_pasar(&e, 60, 0); V(!memcmp(F, F0, sizeof F));                     /* transmitiendo o sin batería, no */
	deja_pasar(&e, 60, 1); V(memcmp(F, F0, sizeof F));
	memcpy(F0, F, sizeof F); deja_pasar(&e, 300, 1); V(!memcmp(F, F0, sizeof F));     /* una vez */
	/* mapa: elegir por cercanía, alcance y ficha */
	static const char *const t[] = { "EA1ZZ-9>APRS:!3632.78N/00617.54W>", "EA2ZZ>APRS:!3641.78N/00617.54W-", "EA3ZZ>APRS:>sin posicion", "EA4ZZ>APRS:!3831.78N/00617.54W-" };
	for (int i = 0; i < 4; i++) { const int k = ax25_from_tnc2(t[i], f, sizeof f); mando_oida(&M, f, k); }
	pulsa("O4"); EN(P_MAPA); V(alcance_m[M.v.alcance] >= 18000 && M.v.sel == 0);
	pulsa("O"); EN(P_FICHA); V(!strcmp(M.v.con, "EA1ZZ-9")); pulsa("Bu"); EN(P_MAPA); pulsa("O"); V(!strcmp(M.v.con, "EA2ZZ")); pulsa("BuuO"); V(!strcmp(M.v.con, "EA1ZZ-9")); pulsa("B");
	for (int i = 0; i < 20; i++) pulsa("*");
	V(M.v.alcance == 0);
	for (int i = 0; i < 20; i++) pulsa("#");
	V(M.v.alcance == n_alcances - 1);
	/* hombre al agua: también bloqueada y escribiendo; nada le quita el sitio hasta acabarlo */
	pulsa("!BO6"); EN(P_ESCRIBIR); pulsa("!a"); EN(P_BRUJULA); V(M.aj.mob && !strcmp(M.v.destino.nombre, "MOB")); const int32_t la = M.v.destino.lat_e5;
	pulsa("d"); V(!strcmp(M.v.destino.nombre, "MOB")); pulsa("!B!4O"); EN(P_FICHA); pulsa("O"); V(!strcmp(M.v.aviso, "MOB IS ACTIVE") && M.v.destino.lat_e5 == la);
	deja_pasar(&e, 30, 1);
	/* se apaga y se enciende: el indicativo, la frecuencia, los mensajes y el MOB siguen ahí; el mensaje pendiente ya no sale solo */
	memset(&M, 0x33, sizeof M); memoria_arranca(&e, &M, &fl, mem, 1, 4);
	V(!strcmp(M.aprs.yo, "EA7JRS-7") && M.vfo.l[0].c.hz == 145600000 && M.aprs.msj.n == 1 && M.aprs.msj.m[0].estado == MSJ_SIN_ACUSE && M.aprs.msj.m[0].viejo);
	EN(P_BRUJULA); V(M.aj.mob && M.v.destino.hay && M.v.destino.lat_e5 == la);
	M.v.tx_abierta = 1; for (int i = 0; i < 100; i++) V(!mando_tic(&M, 1000, f, sizeof f)); M.v.tx_abierta = 0;
	pulsa("!a"); V(M.v.pregunta && M.aj.mob); pulsa("B"); V(M.aj.mob); pulsa("!a"); pulsa("O"); V(!M.aj.mob && !M.v.destino.hay);
	pulsa("!*!a"); V(M.v.bloqueo && M.aj.mob); pulsa("!*");
	/* mensajes u otros datos dañados en la flash: no se cargan */
	static msj_t j; j = M.aprs.msj; j.n = 200; V(!msj_repasa(&j)); j = M.aprs.msj; j.m[0].estado = 77; V(!msj_repasa(&j)); j = M.aprs.msj; memset(j.m[0].texto, 'a', sizeof j.m[0].texto); V(!msj_repasa(&j));
	static vfo_guardado_t g; static vfo_t v; vfo_inicio(&v, mem, 1); memset(&g, 0xEE, sizeof g); vfo_recupera(&v, &g); V(v.l[0].c.hz == 145500000 && !v.l[0].mr && !v.activo);
	vfo_mr(&v); vfo_a_guardar(&v, &g); vfo_inicio(&v, mem, 1); vfo_recupera(&v, &g); V(v.l[0].mr && v.l[0].c.hz == 144800000); vfo_mr(&v); V(v.l[0].c.hz == 145500000);
	vfo_inicio(&v, 0, 0); vfo_recupera(&v, &g); V(!v.l[0].mr && v.l[0].c.hz == 145500000);          /* la memoria ya no existe */
	/* la flash no va: avisa y no insiste sin fin */
	for (uint32_t i = 0; i < ZONA / GU_SECTOR; i++) rotos[i] = 1;
	memset(F, 0, sizeof F); M.guardar = 1; deja_pasar(&e, 14, 1); V(e.fallos >= 3); deja_pasar(&e, 200, 1); V(e.fallos <= 10);
	memset(rotos, 0, sizeof rotos);
	/* cerrada: ni lo intenta */
	memset(F, 0xFF, sizeof F); memoria_arranca(&e, &M, &fl, mem, 1, 5); memoria_cierra(&e, &M, "NOT SAVING: FLASH IN USE"); V(M.v.aviso[0]);
	M.guardar = 1; pulsa("145650"); deja_pasar(&e, 60, 1); for (uint32_t i = 0; i < ZONA; i++) if (F[i] != 0xFF) { V(!"escribe estando cerrada"); break; }
	/* rastro: 64 puntos bastan para un camino largo */
	static rastro_t ra;
	V(!fuera_f && M.rastro.n <= N_RASTRO); (void)ra;
}

/* ---- alertas, guardia y lo demás ---- */
static alerta_t una(int tipo, int nivel, const char *cl, uint32_t t) { alerta_t a; memset(&a, 0, sizeof a); a.tipo = (uint8_t)tipo; a.nivel = (uint8_t)nivel; strcpy(a.clave, cl); a.s = t; a.veces = 1; return a; }
static int pon1(alertas_t *q, int tipo, int nivel, const char *cl, uint32_t t) { const alerta_t a = una(tipo, nivel, cl, t); return alerta_pon(q, &a); }
static void alertas(void)
{
	static alertas_t q;
	V(!alerta_tono(&q)); alerta_cierra(&q, 5); V(!q.n);
	V(pon1(&q, AL_DSC, NV_AVISO, "a", 10) && pon1(&q, AL_406, NV_SOCORRO, "b", 11) && pon1(&q, AL_DSC, NV_URGENCIA, "c", 12));
	V(q.n == 3 && !strcmp(q.a[0].clave, "b") && !strcmp(q.a[2].clave, "a"));                /* la más grave, delante */
	V(!pon1(&q, AL_406, NV_SOCORRO, "b", 20) && q.n == 3 && q.a[0].s == 20);                 /* la misma: noticias, no otra */
	V(pon1(&q, AL_DSC, NV_SOCORRO, "d", 21) && !strcmp(q.a[1].clave, "d") && q.n == 4);     /* igual de grave: no quita a la que se está leyendo */
	V(!pon1(&q, AL_DSC, NV_AVISO, "e", 22) && pon1(&q, AL_DSC, NV_URGENCIA, "f", 23) && q.n == 4 && strcmp(q.a[3].clave, "a"));
	alerta_cierra(&q, 30); V(!strcmp(q.a[0].clave, "d") && q.n == 3);
	V(!pon1(&q, AL_406, NV_SOCORRO, "b", 629)); V(pon1(&q, AL_406, NV_SOCORRO, "b", 631));   /* 10 minutos */
	memset(&q, 0, sizeof q); pon1(&q, AL_SAME, NV_AVISO, "x", 1); alerta_cierra(&q, 2); V(!pon1(&q, AL_SAME, NV_AVISO, "x", 3) && pon1(&q, AL_SAME, NV_SOCORRO, "x", 4));    /* peor: vuelve */
	int suena = 0; for (int i = 0; i < 7000; i++) { suena += alerta_tono(&q) != 0; alerta_tic(&q, 10); } V(suena > 1900 && suena < 2100 && !alerta_tono(&q));
	uint32_t x = 5;
	for (int i = 0; i < 20000; i++) { x = x * 1103515245u + 12345u; char c[2] = { (char)('a' + (x >> 16) % 12), 0 }; pon1(&q, (int)(x >> 8) % 5, 1 + (int)(x >> 20) % 3, c, (uint32_t)i); if (x >> 28 == 3) alerta_cierra(&q, (uint32_t)i); V(q.n <= N_ALERTAS); for (int j = 1; j < q.n; j++) V(q.a[j - 1].nivel >= q.a[j].nivel); }
}
static void escuchar(void)
{
	static escucha_t e;
	const sintonia_t base_ = { 145500000u, M_FM, DEC_NADA, 0, 0, 0 };
	sintonia_t r;
	int en[N_GUARDIAS] = { 0 }, base = 0, larga = 0, seg = 0;
	/* sin guardia, ni se mueve; con A ocupado, tampoco, y se dice */
	for (int i = 0; i < 1000; i++) { r = escucha_tic(&e, &base_, 0, 0, 10, 0, 0, -120); V(r.hz == base_.hz); }
	for (int i = 0; i < 1000; i++) { r = escucha_tic(&e, &base_, 0, 7, 10, 1, 0, -80); V(r.hz == base_.hz); }
	V(escucha_estado(&e, GU_DSC) == GE_OCUPADO && escucha_estado(&e, GU_SAME) == GE_OFF && e.pct[GU_DSC] == 0);
	/* callado: vistazos repartidos, nunca más de 60 ms fuera, y el porcentaje es el real */
	for (int i = 0; i < 6000; i++) {
		r = escucha_tic(&e, &base_, 0, 7, 10, 0, 0, -120);
		int q = -1; for (int g = 0; g < 3; g++) if (r.hz == gu_sint[g].hz) q = g;
		if (q < 0) { base++; seg = 0; } else { en[q]++; if (++seg > larga) larga = seg; V(r.mudo && r.dec == gu_sint[q].dec); }
	}
	V(larga <= 6 && base > 3500 && en[0] > 400 && en[1] > 400 && en[2] > 400); for (int g = 0; g < 3; g++) V(abs(e.pct[g] - en[g] / 60) <= 2);
	V(escucha_estado(&e, GU_16) == GE_GUARDIA);
	/* portadora en el 16: se queda, con sonido, y vuelve a los 3 s de callarse */
	while ((r = escucha_tic(&e, &base_, 0, 1, 10, 0, 0, -120)).hz != gu_sint[GU_16].hz) { }
	r = escucha_tic(&e, &base_, 0, 1, 10, 1, 0, -70);
	for (int i = 0; i < 500; i++) { r = escucha_tic(&e, &base_, 0, 1, 10, 1, 0, -70); V(r.hz == gu_sint[GU_16].hz && !r.mudo); }
	V(escucha_estado(&e, GU_16) == GE_OYENDO && e.ult_s[GU_16]);
	int n_ = 0; while (escucha_tic(&e, &base_, 0, 1, 10, 0, 0, -120).hz != base_.hz) n_++;
	V(n_ > 290 && n_ < 310);
	/* portadora sin datos en DSC: la suelta en 1,2 s y no la mira en 2 s. Leyendo una llamada, no se va */
	while (escucha_tic(&e, &base_, 0, 2, 10, 0, 0, -120).hz != gu_sint[GU_DSC].hz) { }
	n_ = 0; while (escucha_tic(&e, &base_, 0, 2, 10, 1, 0, -70).hz != base_.hz) n_++;
	V(n_ > 110 && n_ < 130); n_ = 0; while (escucha_tic(&e, &base_, 0, 2, 10, 0, 0, -120).hz == base_.hz) n_++; V(n_ >= 195);
	escucha_tic(&e, &base_, 0, 2, 10, 1, 0, -70); for (int i = 0; i < 300; i++) V(escucha_tic(&e, &base_, 0, 2, 10, 1, 1, -70).hz == gu_sint[GU_DSC].hz);
	/* una pantalla con receptor propio para la guardia, y se dice */
	r = escucha_tic(&e, &base_, 1, 2, 10, 1, 1, -70); V(r.hz == base_.hz && escucha_estado(&e, GU_DSC) == GE_PANTALLA);
	/* SAME: elige el canal más fuerte y mira cada 5 s */
	memset(&e, 0, sizeof e); int same = 0;
	for (int i = 0; i < 12000; i++) { r = escucha_tic(&e, &base_, 0, 8, 10, 0, 0, r.hz == noaa_hz[4] ? -90 : -120); same += r.dec == DEC_SAME && !e.midiendo; }
	V(e.same_canal == 4 && same > 700 && same < 1100);
}
static void dsc_sim(const uint8_t *s, int k) { dsc_inject(s, k); mando_tic(&M, 1000, 0, 0); }
static int mm(uint8_t *s, int i, uint32_t v) { v *= 10; for (int k = 4; k >= 0; k--) { s[i + k] = (uint8_t)(v % 100); v /= 100; } return i + 5; }
static void socorro(void)
{
	static const memoria_t mem[] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } } };
	uint8_t s[40], b[144];
	int i = 0;
	gps_seg(50000, 0, 0);
	mando_inicio(&M, 0, mem, 1, 0); ndsc = 0; nb406 = 0; b406_new(); while (dsc_new() >= 0) { }
	M.v.dbm = -110; mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 145500000);
	/* socorro DSC a medio escribir un mensaje: sale encima, no se traga lo escrito, y la tecla que iba de camino no la cierra */
	pulsa("O6"); EN(P_ESCRIBIR); pulsa("33"); char antes[68]; strcpy(antes, M.ed.t);
	s[i++] = 112; s[i++] = 112; i = mm(s, i, 224123456); s[i++] = 105; { static const uint8_t pos[5] = { 03, 62, 00, 07, 10 }; memcpy(s + i, pos, 5); i += 5; } s[i++] = 14; s[i++] = 31; s[i++] = 100; s[i++] = 127;
	{ uint8_t e = 0; for (int k = 1; k < i; k++) e ^= s[k]; s[i++] = e; }
	dsc_sim(s, i);
	V(ndsc == 1); V(M.al.n == 1 && M.al.a[0].tipo == AL_DSC && M.al.a[0].nivel == NV_SOCORRO && !strcmp(M.al.a[0].clave, "224123456") && M.al.a[0].canal == 16); V(M.al.a[0].hay_pos);
	M.al.vista_ms = 100; pulsa("B"); V(M.al.n == 1); M.al.vista_ms = 800; V(mando_tono(&M)); pulsa("5"); V(M.al.muda && !mando_tono(&M) && !strcmp(M.ed.t, antes));
	pulsa("O"); EN(P_DSC1); V(!M.al.n); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 156525000 && mando_sintonia(&M).dec == DEC_DSC && mando_sintonia(&M).mudo);
	/* escuchar el 16 desde la ficha; BACK vuelve al 70, y a los 5 minutos de silencio también */
	pulsa("#O"); EN(P_DSC); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 156800000 && !mando_sintonia(&M).mudo); pulsa("B"); EN(P_DSC); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 156525000);
	/* 0: onda media y corta, en USB 1,7 kHz por debajo (el centro de los tonos en 1700 Hz), y vuelta al canal 70 */
	pulsa("0"); mando_tic(&M, 100, 0, 0); V(M.v.dsc_banda == 1 && mando_sintonia(&M).hz == 2185800u && mando_sintonia(&M).modo == M_USB && mando_sintonia(&M).dec == DEC_DSCHF);
	pulsa("00000"); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 16802800u && mando_sintonia(&M).dec == DEC_DSCHF);
	pulsa("0"); mando_tic(&M, 100, 0, 0); V(!M.v.dsc_banda && mando_sintonia(&M).hz == 156525000 && mando_sintonia(&M).dec == DEC_DSC);
	pulsa("O"); EN(P_DSC1); pulsa("#O"); for (int k = 0; k < 299; k++) mando_tic(&M, 1000, 0, 0); V(M.v.oir_canal == 16); mando_senal(&M, -80, 1); mando_tic(&M, 1000, 0, 0); mando_senal(&M, -120, 0); for (int k = 0; k < 301; k++) mando_tic(&M, 1000, 0, 0); V(!M.v.oir_canal);
	/* ir a él, y que el MOB mande más */
	pulsa("OO"); EN(P_BRUJULA); V(!strcmp(M.v.destino.nombre, "224123456")); pulsa("B"); EN(P_DSC1); pulsa("BB"); EN(P_ESCRIBIR); V(!strcmp(M.ed.t, antes)); pulsa("!B");
	/* el mismo socorro no vuelve a abrirse; con el teclado bloqueado, la ventana y el MOB siguen mandando */
	dsc_sim(s, i); V(!M.al.n);
	pulsa("!*"); b406_build_mmsi(b, 224, 123456, 3650000, -630000, 1, 0); b406_inject(b, 144); mando_tic(&M, 1000, 0, 0);
	V(nb406 == 1 && M.al.n == 1 && M.al.a[0].tipo == AL_406); pulsa("!a"); V(M.aj.mob); V(M.al.n == 1); M.al.vista_ms = 800; pulsa("O"); EN(P_EPIRB1); V(M.v.bloqueo); pulsa("!*"); pulsa("O"); V(!strcmp(M.v.aviso, "MOB IS ACTIVE")); pulsa("!a"); pulsa("O"); V(!M.aj.mob);
	mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).dec == DEC_406);
	/* la autoprueba se apunta y no alarma; la elección sigue a la baliza aunque entre otra */
	char el[16]; strcpy(el, M.v.elegida); b406_build_mmsi(b, 224, 654321, 0, 0, 0, 1); b406_inject(b, 144); mando_tic(&M, 1000, 0, 0); V(nb406 == 2 && !M.al.n);
	uint8_t ix[NB406]; V(lista_406(ix) == 2 && !strcmp(b406_list[ix[donde_406(&M.v, ix, 2)]].m.hexid, el));
	pulsa("*O"); V(M.v.pregunta); pulsa("O"); V(nb406 == 1 && b406_list[0].m.selftest);         /* borra la que se veía, no la fila */
	/* buscar por señal: el pico guarda el sitio */
	M.v.cual = P_EPIRB; pulsa("#"); EN(P_BUSCAR); mando_senal(&M, -100, 1); mando_tic(&M, 1000, 0, 0); V(mando_sintonia(&M).hz == 121500000 && mando_sintonia(&M).modo == M_AM);
	mando_senal(&M, -70, 1); mando_tic(&M, 1000, 0, 0); mando_senal(&M, -90, 1); for (int k = 0; k < 100; k++) mando_tic(&M, 1000, 0, 0); V(M.bus.pico == -70 && M.bus.pla && M.bus.n == N_SENAL);
	pulsa("O"); M.bus.ms = 10; V(mando_tono(&M) > 400); pulsa("*"); V(M.bus.en406 && !M.bus.hay_pico); pulsa("#0B");
	/* llamada a mi MMSI: escrita con el teclado, sin cambiar de modo */
	pulsa("!B!O"); pulsa("uO"); EN(P_GRUPO); V(M.v.grupo == GR_GUARDIA); pulsa("dO"); EN(P_ESCRIBIR); pulsa("22412345O"); EN(P_ESCRIBIR); V(M.v.aviso[0]); pulsa("7O"); EN(P_GRUPO); V(!strcmp(M.aj.mmsi[0], "224123457"));
	i = 0; s[i++] = 120; s[i++] = 120; i = mm(s, i, 224123457); s[i++] = 100; i = mm(s, i, 224000001); s[i++] = 100; s[i++] = 126; { static const uint8_t ch[6] = { 90, 0, 6, 126, 126, 126 }; memcpy(s + i, ch, 6); i += 6; } s[i++] = 117; { uint8_t e = 0; for (int k = 1; k < i; k++) e ^= s[k]; s[i++] = e; }
	pulsa("!B"); dsc_sim(s, i); V(ndsc == 2); V(M.al.n == 1 && M.al.a[0].nivel == NV_AVISO && M.al.a[0].canal == 6);
	M.al.vista_ms = 800; pulsa("#"); EN(P_DSC1); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 156300000);
	/* guardia: se enciende, y Operación no pierde su frecuencia */
	pulsa("!BOddd*"); EN(P_GUARDIA); pulsa("OdOdO"); V(M.aj.guardia == 7 && ajustes_buenos(&M.aj)); pulsa("!B"); int otros = 0; mando_senal(&M, -120, 0); for (int k = 0; k < 1000; k++) { mando_tic(&M, 10, 0, 0); otros += mando_sintonia(&M).hz != 145500000; } V(otros > 200 && otros < 500 && M.vfo.l[0].c.hz == 145500000);
	M.aj.guardia = 0;
	/* emergencia APRS */
	{ uint8_t f[256]; const int k = ax25_from_tnc2("EA1ZZ-9>APRS:!3640.00N/00608.00W!EMERGENCY ayuda", f, sizeof f); (void)mando_oida(&M, f, k); }
	V(M.al.n == 1 && M.al.a[0].tipo == AL_APRS && !strcmp(M.al.a[0].clave, "EA1ZZ-9")); M.al.vista_ms = 800; pulsa("O"); EN(P_FICHA); V(!strcmp(M.v.con, "EA1ZZ-9"));
	/* timbre de favoritos (CALL RINGER): con fav_ring, al oír una estación anclada salta una alerta NV_AVISO AL_FAV */
	{ M.al.n = 0; M.aprs.bcn.cfg.fav_ring = 1;
	  uint8_t f[256]; int k = ax25_from_tnc2("EA1FAV-9>APRS:!3640.00N/00608.00W>", f, sizeof f); mando_oida(&M, f, k);
	  const int fx = est_busca(&M.aprs.est, "EA1FAV-9"); V(fx >= 0);
	  V(!M.al.n);                                                          /* aún no es favorita: no suena */
	  M.aprs.est.e[fx].fl |= EST_FAV;
	  k = ax25_from_tnc2("EA1FAV-9>APRS:!3640.10N/00608.00W>", f, sizeof f); mando_oida(&M, f, k);
	  V(M.al.n == 1 && M.al.a[0].tipo == AL_FAV && M.al.a[0].nivel == NV_AVISO && !strcmp(M.al.a[0].clave, "EA1FAV-9"));
	  M.aprs.bcn.cfg.fav_ring = 0; M.al.n = 0; }
	/* timbre por proximidad (RNG RINGER): con rng_km y fix propio, una estación dentro del rango avisa; fuera, no */
	{ M.al.n = 0; M.aprs.bcn.cfg.rng_km = 20;
	  gps.had_fix = 1; gps.lat_e5 = 3666667; gps.lon_e5 = -613333;         /* nuestra posición: 36 40.00 N, 006 08.00 W */
	  uint8_t f[256]; int k;
	  mando_tic(&M, 3000, 0, 0);                                          /* separa en el tiempo de las oídas anteriores */
	  k = ax25_from_tnc2("EA1FAR-9>APRS:!3740.00N/00608.00W>", f, sizeof f); mando_oida(&M, f, k);   /* ~111 km: lejos */
	  V(!M.al.n);
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1NR-9>APRS:!3641.00N/00608.00W>", f, sizeof f); mando_oida(&M, f, k);  /* ~1,9 km: cerca */
	  V(M.al.n == 1 && M.al.a[0].tipo == AL_RNG && M.al.a[0].nivel == NV_AVISO && !strcmp(M.al.a[0].clave, "EA1NR-9"));
	  const int ri = est_busca(&M.aprs.est, "EA1NR-9"); V(ri >= 0 && (M.aprs.est.e[ri].fl & EST_RNG));  /* marcada, no repite */
	  M.aprs.bcn.cfg.rng_km = 0; M.al.n = 0; gps.had_fix = 0; }
	/* Voice Alert: el subtono es por región (R1/Europa 136,5 Hz; R2/América 100,0 Hz). Con voice_alert, una estación oída con ese tono avisa (AL_VA)
	 * y queda marcada EST_VA; con el tono de otra región o sin tono, no; y pierde la marca al oírla sin él */
	bandas_region(2); V(baliza_va_ctcss10(&M.aprs.bcn.cfg) == 1000); bandas_region(1); V(baliza_va_ctcss10(&M.aprs.bcn.cfg) == 1365);   /* R1: 136,5 Hz */
	M.aprs.bcn.cfg.va_r3_tono10 = 0; bandas_region(3); V(baliza_va_ctcss10(&M.aprs.bcn.cfg) == 1365);   /* R3 sin elegir: 136,5 por defecto */
	M.aprs.bcn.cfg.va_r3_tono10 = 885; V(baliza_va_ctcss10(&M.aprs.bcn.cfg) == 885);                    /* R3 con tono propio (88,5 Hz) */
	M.aprs.bcn.cfg.va_r3_tono10 = 0; bandas_region(1);
	{ V(baliza_va_tono10(&M.aprs.bcn) == 0); M.aprs.bcn.cfg.voice_alert = 1; V(baliza_va_tono10(&M.aprs.bcn) == 1365);
	  M.al.n = 0; uint8_t f[256]; int k;
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1NT-7>APRS:!3641.00N/00608.00W>", f, sizeof f); mando_oida_tono(&M, f, k, 1000);   /* 100,0 Hz: tono de otra región, no avisa en R1 */
	  V(!M.al.n);
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1VA-7>APRS:!3641.00N/00608.00W>", f, sizeof f); mando_oida_tono(&M, f, k, 1365);   /* 136,5 Hz: en alcance simplex */
	  V(M.al.n == 1 && M.al.a[0].tipo == AL_VA && M.al.a[0].nivel == NV_AVISO && !strcmp(M.al.a[0].clave, "EA1VA-7"));
	  int vi = est_busca(&M.aprs.est, "EA1VA-7"); V(vi >= 0 && (M.aprs.est.e[vi].fl & EST_VA));
	  int ni = est_busca(&M.aprs.est, "EA1NT-7"); V(ni >= 0 && !(M.aprs.est.e[ni].fl & EST_VA));
	  M.aprs.bcn.cfg.voice_alert = 0; M.al.n = 0; }
	/* tarjeta emergente de RX coloreada por clase: estación de posición (verde), WX (cian), objeto (ámbar); caduca sola */
	{ ajustes_t d; ajustes_fabrica(&d); V(d.bcn.popup == 2); }              /* de fábrica, encendida */
	{ M.aprs.bcn.cfg.popup = 2; M.v.pop.ms = 0; uint8_t f[256]; int k;
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1PP-7>APRS:!3641.10N/00608.00W>casa", f, sizeof f); mando_oida(&M, f, k);
	  V(M.v.pop.ms && M.v.pop.cls == POP_POS && !strcmp(M.v.pop.head, "NEW STATION") && !strcmp(M.v.pop.l1, "EA1PP-7"));
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1WX-7>APRS:!3641.20N/00608.00W_090/005g010t070", f, sizeof f); mando_oida(&M, f, k);
	  V(M.v.pop.ms && M.v.pop.cls == POP_WX);
	  mando_tic(&M, 3000, 0, 0);
	  k = ax25_from_tnc2("EA1OB-7>APRS:;LEADER   *111111z3641.30N/00608.00W>obj", f, sizeof f); mando_oida(&M, f, k);
	  V(M.v.pop.ms && M.v.pop.cls == POP_OBJ);
	  mando_tic(&M, 6000, 0, 0); V(!M.v.pop.ms);                    /* 5 s: la tarjeta caduca sola */
	  k = ax25_from_tnc2("EA1PP-7>APRS:!3641.10N/00608.00W>casa", f, sizeof f); mando_oida(&M, f, k); V(!M.v.pop.ms);      /* ya oída: sin tarjeta */
	  if (!M.aprs.yo[0]) strcpy(M.aprs.yo, "EA7JRS-7");                /* sin indicativo propio no hay mensajes */
	  { const uint8_t antes_ = M.aj.luz; M.aj.luz = 1; M.luz_ms = 9000; V(!mando_luz(&M));       /* con la pantalla apagada: la estación nueva no la enciende, el mensaje sí */
	    k = ax25_from_tnc2("EA1PQ-7>APRS:!3641.10N/00608.00W>casa", f, sizeof f); mando_oida(&M, f, k); V(M.v.pop.ms && !mando_luz(&M));
	    k = ax25_from_tnc2("EA1PQ-7>APRS::BLN1     :prueba de luz", f, sizeof f); mando_oida(&M, f, k); V(M.v.pop.ms && M.v.pop.cls == POP_MSG && mando_luz(&M)); M.aj.luz = antes_; }
	  M.aprs.bcn.cfg.popup = 0; M.v.pop.ms = 0; }
	/* SAME */
	{ static int16_t o[40000]; static const char *h = "ZCZC-WXR-TOR-036047+0030-3591405-KOKX/NWS-"; for (int v = 0; v < 3; v++) { memset(o, 0, sizeof o); const int k = same_modulate(h, 9000, o, 30000); same_samples(o, k + 8000); } for (int k = 0; k < 12; k++) { memset(o, 0, 16000); same_samples(o, 8000); mando_tic(&M, 1000, 0, 0); }
	  V(M.v.n_same == 1 && M.al.n && M.al.a[0].tipo == AL_SAME && M.al.a[0].nivel == 3 && M.same[0].mia); M.al.vista_ms = 800; pulsa("O"); EN(P_SAME); }
	/* VOR: con solo sintonizar entre 108 y 117,975 MHz en AM; al cambiar de frecuencia empieza de cero */
	V(nav_en(107999999) == NAV_NO && nav_en(108000000) == NAV_VOR && nav_en(108100000) == NAV_ILS && nav_en(108150000) == NAV_ILS && nav_en(108200000) == NAV_VOR && nav_en(111950000) == NAV_ILS && nav_en(112100000) == NAV_VOR && nav_en(117975000) == NAV_VOR && nav_en(118000000) == NAV_NO);
	pulsa("!B"); { const vfo_t antes_ = M.vfo; V(vfo_poner(&M.vfo, 113000000)); mando_tic(&M, 100, 0, 0); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).hz == 113000000 && mando_sintonia(&M).modo == M_AM && mando_sintonia(&M).dec == DEC_VOR);
	  strcpy(vorid.id, "JRZ"); vorid.estado = VID_SEGURO; vor.estado = VOR_BIEN; mando_tic(&M, 100, 0, 0); V(vorid.estado == VID_SEGURO); vfo_poner(&M.vfo, 117800000); mando_tic(&M, 100, 0, 0); mando_tic(&M, 100, 0, 0); V(vorid.estado == VID_NADA && vor.estado == VOR_NADA);
	  vfo_poner(&M.vfo, 121500000); mando_tic(&M, 100, 0, 0); V(mando_sintonia(&M).dec != DEC_VOR); M.vfo = antes_; mando_tic(&M, 100, 0, 0); }
	/* satélites: el orden, seguirlo, y que la bajada solo se sintonice con el satélite arriba */
	pulsa("!BOdd7"); EN(P_SAT); mando_tic(&M, 1000, 0, 0); pulsa("O"); EN(P_SAT1); V(nsats == 10);
	for (int k = 0; k < 6000; k++) mando_tic(&M, 100, 0, 0);
	V(M.pas.hay && M.pas.n_camino == N_CAMINO && (mando_sintonia(&M).hz == M.pas.bajada) == (M.pas.ahora.el > 0)); pulsa("##*uu"); V(M.pas.ajuste_hz == 1000 && M.v.pag == 1);
	pulsa("!B");
}

/* ---- SCOPE ---- */
static int aire_de_prueba(uint32_t hz, int con30) { return hz == 145400000u && con30 ? -80 : hz == 145600000u ? -95 : -120 - (int)(hz / 5000u % 3); }
static int pasada_de(barrido_t *b, int con30)
{
	uint32_t hz; int fin = 0, k = 0;
	for (; k < BAR_N && barrido_pide(b, &hz); k++) fin = barrido_nivel(b, hz, aire_de_prueba(hz, con30));
	return fin && k == BAR_N;
}
static int fm_cuantas(const ajustes_t *a) { int k = 0; while (k < FM_MEMORIAS && a->fm_mem[k]) k++; return k; }
static void scope(void)
{
	static const memoria_t mem[] = { { "UNO", { 145600000u, 0, 0, M_FM, 0, 12500u, 0 } }, { "LEJOS", { 433500000u, 0, 0, M_FM, 0, 12500u, 0 } }, { "DOS", { 145601000u, 0, 0, M_FM, 0, 12500u, 0 } } };
	static barrido_t b;
	uint32_t hz = 0;
	b.vano = 2; barrido_abre(&b, 145500000u, mem, 3);
	V(b.centro == 145500000u && barrido_hz(&b, 0) == 145250000u && barrido_hz(&b, BAR_N - 1) == 145750000u && b.marca == BAR_N / 2 && !b.hay);
	V(b.canal[70] == 1 && !b.canal[69] && !b.canal[71]);            /* la memoria cae en su punto; la segunda del mismo punto no la pisa */
	V(barrido_dbm(&b, 30) == -200 && barrido_pide(&b, &hz) && hz == 145250000u);
	V(!barrido_nivel(&b, 145255000u, -60) && b.i == 0);             /* un nivel de otra frecuencia no cuenta */
	V(pasada_de(&b, 1) && b.hay && b.pasadas == 1 && barrido_dbm(&b, 30) == -80 && barrido_dbm(&b, 70) == -95 && b.ruido <= -120 && b.ruido >= -122);
	V(barrido_senal(&b, 30) && barrido_senal(&b, 70) && !barrido_senal(&b, 10) && !barrido_senal(&b, 31));
	V(barrido_salta(&b, 1) && b.marca == 70 && barrido_salta(&b, 1) && b.marca == 30 && barrido_salta(&b, -1) && b.marca == 70);
	V(barrido_tono(&b, 0, 30) >= 11 && barrido_tono(&b, 0, 10) <= 2 && barrido_tono(&b, 1, 30) == 0 && b.n_agua == 1);
	/* la señal se va: el pico baja 1 dB por pasada; con MAX, se queda */
	V(pasada_de(&b, 0) && barrido_dbm(&b, 30) <= -120 && b.pico[30] == 200 - 81 && barrido_tono(&b, 0, 30) <= 2 && barrido_tono(&b, 1, 30) >= 11);
	b.max = 1; for (int i = 0; i < 5; i++) pasada_de(&b, 0);
	V(b.pico[30] == 200 - 81 && b.pasadas == 7);
	barrido_borra_picos(&b); V(b.pico[30] == b.ahora[30]);
	for (int i = 0; i < 200; i++) pasada_de(&b, i & 1);
	V(b.n_agua == BAR_FILAS && b.arriba < BAR_FILAS && b.pasadas == 207);
	{ int raro = 0; for (int f = -2; f < BAR_FILAS + 2; f++) for (int i = -2; i < BAR_N + 2; i++) if (barrido_tono(&b, f, i) < 0 || barrido_tono(&b, f, i) >= BAR_TONOS) raro++; V(!raro); }
	/* pausa y escucha: no pide nada, y lo que llegue no entra */
	b.pausa = 1; V(!barrido_pide(&b, &hz) && !barrido_nivel(&b, barrido_hz(&b, b.i), -50)); b.pausa = 0;
	b.oye = 1; V(!barrido_pide(&b, &hz)); b.oye = 0;
	/* más estrecho y más ancho, sobre la marca; mover; los límites */
	b.marca = 70; V(barrido_vano(&b, -1, mem, 3) && b.vano == 1 && b.centro == 145600000u && b.marca == BAR_N / 2 && !b.hay && b.canal[50] == 1 && b.canal[51] == 3);
	V(barrido_vano(&b, -1, mem, 3) && !barrido_vano(&b, -1, mem, 3) && b.vano == 0);
	for (int i = 0; i < 8; i++) barrido_vano(&b, 1, mem, 3);
	V(b.vano == BAR_VANOS - 1 && !barrido_vano(&b, 1, mem, 3));
	barrido_mueve(&b, 1, mem, 3); V(b.centro == 145600000u + 25u * 40000u);
	barrido_centra(&b, 1000000u, mem, 3); V(barrido_hz(&b, 0) == 18000000u);
	barrido_centra(&b, 0xFFFFFFFFu, mem, 3); V(barrido_hz(&b, BAR_N - 1) == 1000000000u);
	for (int i = 0; i < 100; i++) barrido_mueve(&b, 1, mem, 3);
	V(barrido_hz(&b, BAR_N - 1) == 1000000000u);
	/* un punto que no se puede medir no cuenta para el ruido */
	b.vano = 2; barrido_abre(&b, 145500000u, 0, 0);
	for (int k = 0; k < BAR_N && barrido_pide(&b, &hz); k++) barrido_nivel(&b, hz, k < 60 ? -200 : -118);
	V(b.hay && barrido_dbm(&b, 10) == -200 && barrido_dbm(&b, 80) == -118 && b.ruido == -118 && !barrido_senal(&b, 10));

	/* con las teclas */
	static const memoria_t m1[] = { { "UNO", { 145600000u, 0, 0, M_FM, 0, 12500u, 0 } } };
	mando_inicio(&M, 0, m1, 1, 3);
	vfo_poner(&M.vfo, 7100000u); mando_funcion(&M, FN_SCOPE); EN(P_OPERACION); V(M.v.aviso[0]);       /* la onda corta va por otro receptor */
	pulsa(" "); vfo_poner(&M.vfo, 145500000u); mando_funcion(&M, FN_SCOPE); EN(P_SCOPE);
	mando_tic(&M, 5, 0, 0);
	sintonia_t q = mando_sintonia(&M);
	V(q.mide && q.mudo && q.hz == 145250000u && M.bar->vano == 2);
	V(!mando_nivel(&M, 145000000u, -60) && mando_sintonia(&M).hz == 145250000u);       /* de otra frecuencia */
	{ int fin = 0, k = 0; for (; k < 200 && !fin; k++) { q = mando_sintonia(&M); fin = mando_nivel(&M, q.hz, aire_de_prueba(q.hz, 1)); } V(fin && k == BAR_N && M.bar->hay); }
	V(mando_sintonia(&M).hz == 145250000u && mando_sintonia(&M).mide);     /* y sigue con otra pasada */
	pulsa("6"); V(M.bar->marca == 70); pulsa("#"); V(M.bar->marca == 71); pulsa("*"); V(M.bar->marca == 70 && M.v.bar->canal[70] == 1);
	pulsa("7"); V(M.bar->ref == 70); pulsa("4"); V(M.bar->marca == 30); pulsa("7"); V(M.bar->ref == 30); pulsa("7"); V(M.bar->ref == -1);
	pulsa("0"); mando_tic(&M, 5, 0, 0); q = mando_sintonia(&M); V(M.bar->pausa && !q.mide && q.mudo && q.hz == 145400000u);
	pulsa("2"); mando_tic(&M, 5, 0, 0); q = mando_sintonia(&M); V(M.bar->oye && !M.bar->pausa && !q.mide && !q.mudo && q.hz == 145400000u && q.modo == M_FM);
	V(!mando_nivel(&M, q.hz, -50));
	pulsa("0"); mando_tic(&M, 5, 0, 0); V(!M.bar->oye && !M.bar->pausa && mando_sintonia(&M).mide);
	pulsa("8"); V(M.bar->max); pulsa(" 9"); V(M.bar->fija); pulsa(" 89 ");
	pulsa("u"); V(M.bar->centro == 145500000u + 25u * 5000u && !M.bar->hay); pulsa("d");
	pulsa("3"); V(M.bar->vano == 3); pulsa("1111"); V(M.bar->vano == 0 && M.v.aviso[0]); pulsa(" ");
	V(M.bar->centro == 145400000u);         /* al cambiar de anchura se centra en la marca */
	M.bar->marca = 60; pulsa("5"); V(M.bar->marca == 50 && M.bar->centro == 145410000u);
	/* SCOPE solo tiene memoria mientras se ve (en la radio la comparte): al volver de otra pantalla se abre de nuevo, donde
	 * estaba y como estaba, aunque entretanto le hayan pisado la memoria */
	pulsa("3"); pulsa("8"); V(M.bar->vano == 1 && M.bar->max && M.bar_vivo);
	{ const uint32_t c0 = M.bar->centro; mando_tic(&M, 5, 0, 0);
	  mando_funcion(&M, FN_ABOUT); mando_tic(&M, 5, 0, 0); V(!M.bar_vivo); memset(M.bar, 0xA5, sizeof *M.bar);
	  pulsa("B"); EN(P_SCOPE); V(M.bar_vivo && M.bar->centro == c0 && M.bar->vano == 1 && M.bar->max && !M.bar->fija && !M.bar->hay && M.bar->marca == BAR_N / 2);
	  mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).mide);
	  pulsa("1"); pulsa("8"); V(M.bar->vano == 0 && !M.bar->max); pulsa("3"); pulsa("3"); V(M.bar->vano == 2); barrido_centra(M.bar, c0, m1, 1); M.bar->marca = 50; }
	pulsa("O"); EN(P_OPERACION); V(vfo_ahora(&M.vfo)->hz == 145410000u);
	/* banda aérea: se escucha en AM. Y el hueco del receptor no cuelga nada */
	vfo_poner(&M.vfo, 121500000u); mando_funcion(&M, FN_SCOPE); pulsa("2"); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).modo == M_AM); pulsa("!B");
	vfo_poner(&M.vfo, 600000000u); mando_funcion(&M, FN_SCOPE); barrido_centra(M.bar, 700000000u, m1, 1);
	mando_tic(&M, 5, 0, 0); q = mando_sintonia(&M); V(!q.mide && M.bar->hay && barrido_dbm(M.bar, 50) == -200);
	pulsa("!B"); EN(P_OPERACION);
	/* radio comercial: pantalla propia; el RDS es de la emisora sintonizada y al cambiar se empieza de cero */
	vfo_poner(&M.vfo, 145500000u); mando_tic(&M, 5, 0, 0);
	mando_funcion(&M, FN_FM); EN(P_FM); mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).modo == M_WFM && M.fm_puesta == 98000000u && !mando_sintonia(&M).mudo);
	for (int s = 0; s < 4; s++) for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(10 << 5 | s), (uint16_t)(0xE0CD + r), (uint16_t)("MAR  FM "[s * 2] << 8 | "MAR  FM "[s * 2 + 1]));
	V(!strcmp(rds_name(), "MAR  FM ") && rds_pi() == 0xE21A && rds_pty() == 10);
	mando_tic(&M, 5, 0, 0); V(rds_pi() == 0xE21A);                 /* sin moverse, se queda */
	pulsa("u"); mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0); V(M.fm_puesta == 98100000u && !rds_pi() && !rds_name()[0]);
	pulsa("d"); V(vfo_ahora(&M.vfo)->hz == 98000000u);
	/* «FM traffic» Switch: otra emisora de la red (EON) da tráfico (14B): va a su frecuencia enlazada y vuelve al acabar */
	{
		const char on[] = "MAR NEWS", ps[] = "MAR  FM ";
		aj_pon(&M.aj, vfo_ahora(&M.vfo), AJ_FM_TRAF, 2); ajustes_sella(&M.aj);
		for (int vez = 0; vez < 2; vez++) {
			mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0); V(M.fm_puesta == 98000000u && !M.fm.salto);
			for (int s2 = 0; s2 < 4; s2++) for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(1 << 10 | s2), (uint16_t)r, (uint16_t)(ps[s2 * 2] << 8 | ps[s2 * 2 + 1]));
			for (int g = 0; g < 4; g++) for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(0xE000 | 1 << 10 | r << 4 | g), (uint16_t)(on[g * 2] << 8 | on[g * 2 + 1]), 0xE21B);
			for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(0xE000 | 1 << 10 | r << 4 | 5), (uint16_t)(41 << 8 | 79), 0xE21B);   /* 14A: 91,6 aquí es 95,4 allí */
			V(rds_on(0) && rds_on(0)->mapped == 79);
			rds_group(0, 0xE21A, (uint16_t)(0xE800 | 1 << 10 | 1 << 3), 0xE21A, 0xE21B);       /* 14B: su aviso empieza */
			M.v.aviso[0] = 0; mando_tic(&M, 5, 0, 0);
			V(M.fm.salto && vfo_ahora(&M.vfo)->hz == 95400000u && !strcmp(M.v.aviso, "TRAFFIC: MAR NEWS 95.4"));
			mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0); V(M.fm_puesta == 95400000u && !rds_pi() && M.fm.salto);
			if (!vez) {                     /* allí se oye el aviso y, al apagarse, vuelve */
				for (int r = 0; r < 2; r++) rds_group(0, 0xE21B, (uint16_t)(1 << 10 | 1 << 4), (uint16_t)r, 0);
				mando_tic(&M, 5, 0, 0); V(M.fm.salto && rds_ta());
				for (int r = 0; r < 2; r++) rds_group(0, 0xE21B, (uint16_t)(1 << 10), (uint16_t)r, 0);
				mando_tic(&M, 5, 0, 0);
			} else { for (int k = 0; k < 2; k++) mando_tic(&M, 60000, 0, 0); V(M.fm.salto); mando_tic(&M, 60000, 0, 0); }    /* el aviso no llega: a los 3 minutos, de vuelta */
			V(!M.fm.salto && vfo_ahora(&M.vfo)->hz == 98000000u && !strcmp(M.v.aviso, "BACK TO THE STATION"));
		}
		/* sintonizar a mano mientras tanto: se queda donde se ha ido */
		mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0);
		for (int g = 0; g < 4; g++) for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(0xE000 | 1 << 10 | r << 4 | g), (uint16_t)(on[g * 2] << 8 | on[g * 2 + 1]), 0xE21B);
		for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(0xE000 | 1 << 10 | r << 4 | 5), (uint16_t)(41 << 8 | 79), 0xE21B);
		rds_group(0, 0xE21A, (uint16_t)(0xE800 | 1 << 10 | 1 << 3), 0xE21A, 0xE21B);
		mando_tic(&M, 5, 0, 0); V(M.fm.salto); pulsa("u"); mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0);
		V(!M.fm.salto && vfo_ahora(&M.vfo)->hz == 95500000u);
		/* Alert: lo dice y no se mueve */
		aj_pon(&M.aj, vfo_ahora(&M.vfo), AJ_FM_TRAF, 1); ajustes_sella(&M.aj);
		vfo_poner(&M.vfo, 98000000u); mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0);
		for (int g = 0; g < 4; g++) for (int r = 0; r < 2; r++) rds_group(0, 0xE21A, (uint16_t)(0xE000 | 1 << 10 | r << 4 | g), (uint16_t)(on[g * 2] << 8 | on[g * 2 + 1]), 0xE21B);
		rds_group(0, 0xE21A, (uint16_t)(0xE800 | 1 << 10 | 1 << 3), 0xE21A, 0xE21B);
		M.v.aviso[0] = 0; mando_tic(&M, 5, 0, 0); V(!M.fm.salto && vfo_ahora(&M.vfo)->hz == 98000000u && !strcmp(M.v.aviso, "TRAFFIC: MAR NEWS"));
		pulsa(" ");
	}
	/* teclear: tres cifras, o cuatro si empieza por 1; * borra una; fuera de la banda, no */
	pulsa("99"); V(M.fm.n_tec == 2 && vfo_ahora(&M.vfo)->hz == 98000000u); pulsa("*"); V(M.fm.n_tec == 1); pulsa("16"); V(!M.fm.n_tec && vfo_ahora(&M.vfo)->hz == 91600000u);
	pulsa("1011"); V(vfo_ahora(&M.vfo)->hz == 101100000u); pulsa("109"); V(M.fm.n_tec == 3); pulsa("9"); V(!M.fm.n_tec && vfo_ahora(&M.vfo)->hz == 101100000u && M.v.aviso[0]); pulsa(" ");
	pulsa("86"); pulsa("B"); V(!M.fm.n_tec); EN(P_FM); pulsa("860"); V(vfo_ahora(&M.vfo)->hz == 101100000u); pulsa(" ");
	/* los extremos dan la vuelta */
	pulsa("1080u"); V(vfo_ahora(&M.vfo)->hz == 87500000u); pulsa("d"); V(vfo_ahora(&M.vfo)->hz == 108000000u);
	/* buscar: lo pide, y la radio dice dónde ha parado; cualquier tecla lo para */
	pulsa("980O"); mando_tic(&M, 5, 0, 0); V(M.fm.busca == 1 && mando_sintonia(&M).busca == 1 && mando_sintonia(&M).hz == 98000000u);
	mando_emisora(&M, 101100000u); mando_tic(&M, 5, 0, 0); V(!M.fm.busca && vfo_ahora(&M.vfo)->hz == 101100000u && !mando_sintonia(&M).busca);
	mando_emisora(&M, 91600000u); V(vfo_ahora(&M.vfo)->hz == 101100000u);          /* sin búsqueda pedida, no mueve nada */
	pulsa("O"); V(M.fm.busca); mando_emisora(&M, 0); V(!M.fm.busca && M.v.aviso[0] && vfo_ahora(&M.vfo)->hz == 101100000u); pulsa(" ");
	pulsa("O"); V(M.fm.busca); pulsa("B"); V(!M.fm.busca); EN(P_FM);
	/* guardar, la lista, sintonizar por su número y borrar */
	pulsa("# "); V(M.aj.fm_mem[0] == 1011 && !M.aj.fm_mem[1] && ajustes_buenos(&M.aj)); pulsa("#"); V(!M.aj.fm_mem[1] && M.v.aviso[0]); pulsa(" ");
	pulsa("916# 980# "); V(M.aj.fm_mem[1] == 916 && M.aj.fm_mem[2] == 980);
	pulsa("*"); V(M.fm.lista && M.fm.sel == 2); pulsa("1"); V(!M.fm.lista && vfo_ahora(&M.vfo)->hz == 101100000u);
	pulsa("*d"); V(M.fm.sel == 1); pulsa("O"); V(vfo_ahora(&M.vfo)->hz == 91600000u && !M.fm.lista);
	pulsa("*7"); V(M.fm.lista && vfo_ahora(&M.vfo)->hz == 91600000u);              /* el 7 está vacío */
	pulsa("*"); V(M.aj.fm_mem[0] == 1011 && M.aj.fm_mem[1] == 980 && !M.aj.fm_mem[2] && ajustes_buenos(&M.aj)); pulsa("B"); V(!M.fm.lista); EN(P_FM);
	for (int i = 0; i < 12; i++) { char t[16]; snprintf(t, sizeof t, "%d# ", 900 + i); pulsa(t); }
	V(M.aj.fm_mem[9] == 907 && fm_cuantas(&M.aj) == 10);
	/* al salir, el VFO vuelve a donde estaba */
	pulsa("B"); mando_tic(&M, 5, 0, 0); mando_tic(&M, 5, 0, 0); EN(P_OPERACION); V(vfo_ahora(&M.vfo)->hz == 145500000u && vfo_ahora(&M.vfo)->modo == M_FM && !M.fm_puesta && !M.fm_dentro);
	/* si ya se estaba en una emisora comercial, se queda en ella */
	vfo_poner(&M.vfo, 99500000u); mando_funcion(&M, FN_FM); EN(P_FM); V(vfo_ahora(&M.vfo)->hz == 99500000u); pulsa("u!B"); mando_tic(&M, 5, 0, 0); V(vfo_ahora(&M.vfo)->hz == 99600000u);
	vfo_poner(&M.vfo, 145500000u); mando_tic(&M, 5, 0, 0);
}
static int oye_audio(dec_t dec, const int16_t *x, int nx)       /* a trozos, como llega; devuelve las tramas que salen */
{
	uint8_t f[AX25_MAX];
	int tramas = 0;
	for (int i = 0; i < nx; i += 240) modem_audio(dec, x + i, nx - i < 240 ? nx - i : 240);
	while (modem_saca(f, sizeof f) > 0) tramas++;
	return tramas;
}
static int vuelve(dec_t dec, const int16_t *x, int nx, uint8_t g[AX25_MAX])        /* una trama, y solo una: su largo */
{
	modem_reinicia();
	for (int i = 0; i < nx; i += 480) modem_audio(dec, x + i, nx - i < 480 ? nx - i : 480);
	{ static const int16_t nada[120]; for (int i = 0; i < (dec == DEC_APRS12 ? 160 : 80); i++) modem_audio(dec, nada, 120); }   /* las arregladas esperan lo que dura la trama más larga */
	const int n1 = modem_saca(g, AX25_MAX);
	uint8_t otra[AX25_MAX];
	return modem_saca(otra, AX25_MAX) ? -1 : n1;
}
static void modems(void)
{
	static const memoria_t mem[] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } } };
	static int16_t x[60000];
	uint8_t f[AX25_MAX], g[AX25_MAX];
	int k, nx;
	/* qué módem toca */
	V(modem_de(MODEM_1200, 144800000u) == MD_AFSK1200 && modem_de(MODEM_4800, 432500000u) == MD_FSK4800 && modem_de(MODEM_OFF, 144800000u) == MD_NADA);
	V(modem_de(MODEM_1200, 10147600u) == MD_HF300 && modem_de(MODEM_4800, 14099600u) == MD_HF300 && modem_de(MODEM_OFF, 10147600u) == MD_NADA);      /* en onda corta, siempre a 300 */
	V(modem_de(MODEM_1200, 29250000u) == MD_AFSK1200 && modem_de(MODEM_1200, 1800000u) == MD_NADA && modem_de(77, 144800000u) == MD_AFSK1200);
	V(modem_emite(MD_AFSK1200) && modem_emite(MD_FSK4800) && modem_emite(MD_FSK9600) && !modem_emite(MD_HF300) && !modem_emite(MD_NADA));
	/* 9600 pide un canal de 25 kHz: solo de 400 MHz arriba; en 2 m y en 10 m, el de 1200 */
	V(modem_de(MODEM_9600, 432500000u) == MD_FSK9600 && modem_de(MODEM_9600, 144800000u) == MD_AFSK1200 && modem_de(MODEM_9600, 29250000u) == MD_AFSK1200 && modem_de(MODEM_9600, 10147600u) == MD_HF300);
	V(!strcmp(modem_nombre(MD_FSK9600), "FSK 9600") && !strcmp(modem_nombre((modem_t)9), "MODEM OFF"));
	V(modem_tx_hz(MD_FSK9600) == 48000u && modem_tx_hz(MD_FSK4800) == 24000u && !modem_tx_hz(MD_AFSK1200) && modem_tx_desvio(MD_FSK9600) == 3000u && modem_tx_desvio(MD_FSK4800) == 1200u);
	V(modem_ancho_hz(MD_FSK9600) == 16000u && modem_ancho_hz(MD_FSK4800) == 8000u && !modem_ancho_hz(MD_AFSK1200));
	V(receptor_de(10147600u, M_APRS) == RX_SI4732 && receptor_de(144800000u, M_APRS) == RX_BK4819 && receptor_de(1000000u, M_APRS) == RX_NINGUNO && receptor_de(700000000u, M_APRS) == RX_NINGUNO);
	/* lo que se pide a la placa en cada caso */
	mando_inicio(&M, 0, mem, 1, 3); modem_reinicia();
	strcpy(M.aj.bcn.indicativo, "EA7JRS"); aprs_config(&M.aprs, &M.aj.bcn);
	vfo_poner(&M.vfo, 144800000u); V(vfo_modo_poner(&M.vfo, M_APRS)); mando_tic(&M, 5, 0, 0);
	V(mando_sintonia(&M).modo == M_APRS && mando_sintonia(&M).dec == DEC_APRS12);             /* de fábrica: el CMX868, y el procesador con el audio a 12 kHz */
	M.aj.modem = MODEM_4800; mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).modo == M_APRS && mando_sintonia(&M).dec == DEC_APRS48);
	M.aj.modem = MODEM_OFF; mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).modo == M_FM && mando_sintonia(&M).dec == DEC_NADA);
	M.aj.modem = MODEM_1200; V(vfo_poner(&M.vfo, 10147600u)); V(vfo_modo_poner(&M.vfo, M_APRS)); mando_tic(&M, 5, 0, 0);
	V(mando_sintonia(&M).hz == 10147600u && mando_sintonia(&M).modo == M_USB && mando_sintonia(&M).dec == DEC_APRS300);
	{ sonido_t s; M.aj.son.ssb = 0; sonido_de(&M.aj, M_APRS, 10147600u, &s); V(s.si_ssb == 1 && !s.altavoz); M.aj.son.ssb = 4; }     /* 2,2 kHz, aunque el menú diga 0,5 */
	/* una trama a 300 bd, del audio a la lista de estaciones */
	k = ax25_from_tnc2("EA7ZZH-8>APLJRT:!3615.20N/00702.60WY245/005Velero en travesia", f, sizeof f); V(k > 0);
	nx = aire_300(f, k, x, 60000); V(nx > 10000);
	for (int i = 0; i < nx; i += 80) { modem_audio(mando_sintonia(&M).dec, x + i, nx - i < 80 ? nx - i : 80); mando_tic(&M, 10, 0, 0); }
	V(modem_cuenta.tramas == 1 && est_busca(&M.aprs.est, "EA7ZZH-8") >= 0 && M.aprs.est.e[est_busca(&M.aprs.est, "EA7ZZH-8")].vel == 9);
	/* más flojo y con ruido */
	modem_reinicia(); { uint32_t s = 7; for (int i = 0; i < nx; i++) { s = s * 1664525u + 1013904223u; x[i] = (int16_t)(x[i] / 8 + (int32_t)(s >> 23) - 256); } }
	V(oye_audio(DEC_APRS300, x, nx) == 1);
	/* sin pedirlo la sintonía, el audio no va a ningúnx decodificador */
	nx = aire_300(f, k, x, 60000); modem_reinicia(); V(oye_audio(DEC_NADA, x, nx) == 0 && oye_audio(DEC_VOR, x, nx) == 0 && !modem_cuenta.tramas);
	/* FSK 4800: AX.25, FX.25 e IL2P, tal como los manda el DM-32 */
	M.aj.modem = MODEM_4800; V(vfo_poner(&M.vfo, 432500000u)); vfo_modo_poner(&M.vfo, M_APRS); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).dec == DEC_APRS48);
	k = ax25_from_tnc2("EA7ZZJ-7>APLJRT:!3631.80N/00617.00W[/A=000030Tracker por FSK", f, sizeof f);
	for (int fec = FEC_AX25; fec <= FEC_IL2P; fec += FEC_IL2P / 2) {        /* AX.25, FX.25 de 32 e IL2P */
		modem_reinicia(); nx = aire_4800(f, k, fec, x, 60000); V(nx > 3000);
		for (int i = 0; i < nx; i += 240) modem_audio(DEC_APRS48, x + i, nx - i < 240 ? nx - i : 240);
		char ta[200], tb[200]; const int r = modem_saca(g, sizeof g);           /* (IL2P rehace la cabecera: se compara lo que dice) */
		V(r > 0 && ax25_to_tnc2(f, k, ta, sizeof ta) && ax25_to_tnc2(g, r, tb, sizeof tb) && !strcmp(ta, tb) && !modem_saca(g, sizeof g));
	}
	nx = aire_4800(f, k, FEC_AX25, x, 60000);
	for (int i = 0; i < nx; i += 240) { modem_audio(mando_sintonia(&M).dec, x + i, nx - i < 240 ? nx - i : 240); mando_tic(&M, 10, 0, 0); }
	V(est_busca(&M.aprs.est, "EA7ZZJ-7") >= 0);
	/* de un módem a otro y vuelta: cada uno lee lo suyo y nada del otro */
	modem_reinicia(); V(oye_audio(DEC_APRS300, x, nx) == 0);
	nx = aire_300(f, k, x, 60000); V(oye_audio(DEC_APRS48, x, nx) == 0 && oye_audio(DEC_APRS300, x, nx) == 1);
	/* tres tramas sin recogerlas: caben dos, y la tercera se cuenta como perdida */
	modem_reinicia(); nx = aire_4800(f, k, FEC_AX25, x, 60000);
	for (int v = 0; v < 3; v++) { f[k - 1] = (uint8_t)('a' + v); nx = aire_4800(f, k, FEC_AX25, x, 60000); for (int i = 0; i < nx; i += 240) modem_audio(DEC_APRS48, x + i, nx - i < 240 ? nx - i : 240); }
	V(modem_cuenta.tramas == 3 && modem_cuenta.perdidas == 1 && modem_saca(g, sizeof g) == k && g[k - 1] == 'a' && modem_saca(g, sizeof g) == k && g[k - 1] == 'b' && !modem_saca(g, sizeof g));
	V(!modem_saca(g, 10));                                                  /* y una que no cabe donde se pide, no se da a medias */
	/* en 70 cm (sin medir) y en onda corta (solo recibe) no sale ninguna baliza, ni a mano */
	gps_seg(50000, 0, 0); M.v.tx_abierta = 1; M.aj.bcn.modo = BCN_FIJA; M.aj.bcn.cada_s = 60; aprs_config(&M.aprs, &M.aj.bcn);
	{ int sale = 0; for (int i = 0; i < 300; i++) { gps_seg(50001 + i, 0, 0); if (mando_tic(&M, 1000, g, sizeof g)) { sale++; aprs_salio(&M.aprs); } } V(!sale); }
	mando_funcion(&M, FN_BCN); V(!strcmp(M.v.aviso, "TX UNTESTED"));                /* 70 cm: hasta medir los armónicos de la radio, nada */
	V(vfo_poner(&M.vfo, 10147600u)); vfo_modo_poner(&M.vfo, M_APRS); mando_funcion(&M, FN_BCN); V(!strcmp(M.v.aviso, "THIS MODEM ONLY RECEIVES"));
	/* y con el de 1200 vuelven a salir */
	M.aj.modem = MODEM_1200; V(vfo_poner(&M.vfo, 144800000u)); vfo_modo_poner(&M.vfo, M_APRS);
	{ int sale = 0; for (int i = 0; i < 300; i++) { gps_seg(50400 + i, 0, 0); if (mando_tic(&M, 1000, g, sizeof g)) { sale++; aprs_salio(&M.aprs); } } V(sale >= 2); }
	/* ---- emisión en FSK: lo que se da al modulador vuelve por el decodificador, a 4800 y a 9600 ---- */
	V(!modem_tx_muestras(x, 100));                                          /* sin trama preparada, nada */
	V(!modem_tx_pon(MD_AFSK1200, f, k, 0) && !modem_tx_pon(MD_HF300, f, k, 0) && !modem_tx_pon(MD_NADA, f, k, 0) && !modem_tx_pon(MD_FSK9600, f, 0, 0) && !modem_tx_pon(MD_FSK9600, f, AX25_MAX + 1, 0));
	for (int v = 0; v < 2; v++) {
		const modem_t md = v ? MD_FSK9600 : MD_FSK4800;
		const dec_t de = v ? DEC_APRS96 : DEC_APRS48;
		int pico = 0, salto = 0, n1;
		f[k - 1] = (uint8_t)('p' + v);
		V(modem_tx_pon(md, f, k, FEC_AX25));
		nx = 0; while ((n1 = modem_tx_muestras(x + nx, 317)) > 0) { nx += n1; V(nx < 59000); }  /* a trozos de cualquier tamaño */
		V(nx > 3000 && nx % 5 == 0 && !modem_tx_muestras(x, 100));
		for (int i = 0; i < nx; i++) { const int a = abs(x[i]), d = i ? abs(x[i] - x[i - 1]) : abs(x[0]); if (a > pico) pico = a; if (d > salto) salto = d; }
		V(pico == MODEM_TX_PICO); V(salto < 10000);                     /* justo la desviación nominal, y sin escalones: el filtro gaussiano */
		V(abs(x[0]) < 100 && abs(x[nx - 1]) < 100);                    /* empieza y acaba en el centro */
		V(vuelve(de, x, nx, g) == k && !memcmp(f, g, (size_t)k));
		for (int i = 0; i < nx; i++) x[i] = (int16_t)(-x[i] / 4);              /* al revés y más flojo: da igual (NRZI) */
		V(vuelve(de, x, nx, g) == k && !memcmp(f, g, (size_t)k));
		{ uint32_t z = 99; for (int i = 0; i < nx; i++) { z = z * 1664525u + 1013904223u; x[i] = (int16_t)(x[i] + (int)(z >> 22) - 512 + 300); } }     /* con ruido y la portadora descentrada */
		V(vuelve(de, x, nx, g) == k && !memcmp(f, g, (size_t)k));
	}
	{ static uint8_t larga[AX25_MAX]; memcpy(larga, f, 16); larga[14] = 0x03; larga[15] = 0xF0; for (int i = 16; i < AX25_MAX; i++) larga[i] = (uint8_t)(' ' + i % 90);        /* la más larga que cabe */
	  int n1; V(modem_tx_pon(MD_FSK9600, larga, AX25_MAX, FEC_IL2P));        /* no cabe en IL2P: sale como AX.25 */ nx = 0; while ((n1 = modem_tx_muestras(x + nx, 500)) > 0) nx += n1;
	  V(nx <= 4096 * 5 + 15); V(vuelve(DEC_APRS96, x, nx, g) == AX25_MAX && !memcmp(larga, g, AX25_MAX)); }
	/* ---- corrección de errores al emitir: AX.25, FX.25 (16, 32, 64) e IL2P+CRC, a 4800 y a 9600 ----
	 * Cada una vuelve por el decodificador como lo que es. Con un bit del aire cambiado a propósito, AX.25 se pierde y las
	 * otras cuatro la recuperan, y lo dicen */
	f[k - 1] = 'q';
	V(ax25_tx_kind(f, k, FEC_IL2P) == FEC_IL2P && ax25_tx_kind(f, k, FEC_FX25_16) == FEC_FX25_16 && ax25_tx_kind(f, k, 99) == FEC_AX25);
	for (int v = 0; v < 2; v++) for (int fec = 0; fec < FEC_N; fec++) {
		const modem_t md = v ? MD_FSK9600 : MD_FSK4800;
		const dec_t de = v ? DEC_APRS96 : DEC_APRS48;
		int n1;
		V(modem_tx_pon(md, f, k, fec));
		nx = 0; while ((n1 = modem_tx_muestras(x + nx, 480)) > 0) nx += n1;
		{       /* la línea es, bit a bit, la de fsk48.c de WAVE-X+ (la de los trackers), que la radio ya no lleva */
			const uint8_t *lb; const int nl = modem_tx_bits(&lb);
			uint8_t c[36]; int j = 0, igual = 1, r;
			V(fsk48_tx_build(f, k, fec, v ? 200 : 100));
			while ((r = fsk48_chunk(c)) != 0) {
				for (int q = 0; q < 144; q++, j++) if (j < nl) igual &= ((c[q >> 2] >> (6 - 2 * (q & 3)) & 3) == 1) == (lb[j >> 3] >> (7 - (j & 7)) & 1);
				if (r == 2) break;
			}
			V(igual && nl > 600 && j >= nl && j - nl < 144 && nx == (nl + 3) * 5);
		}
		char t1[400], t2[400];
		const int vino = vuelve(de, x, nx, g);
		V(vino > 0 && ax25_to_tnc2(f, k, t1, sizeof t1) && ax25_to_tnc2(g, vino, t2, sizeof t2) && !strcmp(t1, t2) && !modem_cuenta.corregidas);       /* por su texto: IL2P rehace la cabecera */
		V(afsk12_cuenta.tramas == 1 && afsk12_cuenta.limpias == 1);
		/* el bit 224 tras las banderas (60 o 120 de ellas): dentro de la trama en las cinco; el centro del periodo j es la muestra 5j + 7 */
		const int donde = ((v ? 960 : 480) + 224) * 5 + 5;
		for (int i = 0; i < 5; i++) x[donde + i] = (int16_t)-x[donde + i];
		const int otra = vuelve(de, x, nx, g);
		if (fec == FEC_AX25) V(otra == 0);
		else { V(otra > 0 && ax25_to_tnc2(g, otra, t2, sizeof t2) && !strcmp(t1, t2)); V(modem_cuenta.corregidas == 1 && modem_cuenta.tramas == 1); }
	}
	/* una trama que no cabe con corrección sale como AX.25, entera */
	V(ax25_tx_kind(f, AX25_MAX, FEC_FX25_16) == FEC_AX25 && ax25_tx_kind(f, AX25_MAX, FEC_FX25_64) == FEC_AX25 && ax25_tx_kind(f, AX25_MAX, FEC_IL2P) == FEC_AX25);
	/* por el mando: en FSK 4800 y 144,800 la baliza sale y es la misma que se oye; en FSK 9600 y 2 m se queda en AFSK 1200 */
	M.aj.modem = MODEM_4800; V(vfo_poner(&M.vfo, 144800000u)); vfo_modo_poner(&M.vfo, M_APRS); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).dec == DEC_APRS48);
	{ int sale = 0, n1; for (int i = 0; i < 300 && !sale; i++) { gps_seg(51000 + i, 0, 0); sale = mando_tic(&M, 1000, f, sizeof f); } V(sale > 0); aprs_salio(&M.aprs);
	  V(modem_tx_pon(modem_de(M.aj.modem, 144800000u), f, sale, M.aj.fec)); nx = 0; while ((n1 = modem_tx_muestras(x + nx, 480)) > 0) nx += n1;
	  V(vuelve(DEC_APRS48, x, nx, g) == sale && !memcmp(f, g, (size_t)sale)); }
	M.aj.modem = MODEM_9600; mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).dec == DEC_APRS12 && modem_de(M.aj.modem, 144800000u) == MD_AFSK1200);
	V(vfo_poner(&M.vfo, 432500000u)); vfo_modo_poner(&M.vfo, M_APRS); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).dec == DEC_APRS96 && mando_sintonia(&M).modo == M_APRS);
	{ int sale = 0; for (int i = 0; i < 300; i++) { gps_seg(51400 + i, 0, 0); if (mando_tic(&M, 1000, g, sizeof g)) { sale++; aprs_salio(&M.aprs); } } V(!sale); }       /* 70 cm: sin medir, no sale */
	mando_funcion(&M, FN_BCN); V(!strcmp(M.v.aviso, "TX UNTESTED"));
	M.aj.modem = MODEM_1200;
	M.v.tx_abierta = 0; modem_reinicia();
	/* AFSK 1200 por el procesador (señal débil): del audio a 12 kHz a la lista de estaciones, al ritmo de la radio */
	mando_inicio(&M, 0, mem, 1, 3); modem_reinicia();
	strcpy(M.aj.bcn.indicativo, "EA7JRS"); aprs_config(&M.aprs, &M.aj.bcn);
	vfo_poner(&M.vfo, 144800000u); V(vfo_modo_poner(&M.vfo, M_APRS)); mando_tic(&M, 5, 0, 0); V(mando_sintonia(&M).dec == DEC_APRS12);
	k = ax25_from_tnc2("EA7ZZM-9>APLJRT,WIDE1-1:!3630.00N/00612.00W>180/050Por el procesador", f, sizeof f); V(k > 0);
	nx = aire_1200(f, k, FEC_AX25, 16, 0, 1, x, 60000); V(nx > 9000);
	for (int i = 0; i < nx; i += 120) { modem_audio(mando_sintonia(&M).dec, x + i, nx - i < 120 ? nx - i : 120); mando_tic(&M, 10, 0, 0); }
	V(modem_cuenta.tramas == 1 && !modem_cuenta.corregidas && est_busca(&M.aprs.est, "EA7ZZM-9") >= 0 && M.aprs.est.e[est_busca(&M.aprs.est, "EA7ZZM-9")].veces == 1);
	/* plano y con desénfasis, limpio y con ruido (el tono, 4000 de pico: 9 y 6 dB sobre el ruido en 6 kHz), con cada FEC */
	for (int fec = FEC_AX25; fec < FEC_N; fec++) for (int e = 8; e <= 16; e += 8) for (int r = 0; r <= 1400; r += 700) {
		uint8_t g2[AX25_MAX];
		nx = aire_1200(f, k, fec, e, r * e / 16, (uint32_t)(fec * 7 + e + r), x, 60000);
		V(vuelve(DEC_APRS12, x, nx, g2) == k && !memcmp(f, g2, (size_t)k));
		/* la forma en que llegó, para la cuenta de las pruebas (radio/src/oidas.c): la FX.25 también, aunque su AX.25 salga antes */
		int como = -1; const int forma = afsk12_forma(ax25_fcs(f, k), k, &como);
		V(forma == (fec == FEC_AX25 ? RXK_AX25 : fec == FEC_IL2P ? RXK_IL2P : RXK_FX25) && como >= 0 && como <= 2 && (r || !como));
		V(afsk12_forma((uint16_t)(ax25_fcs(f, k) ^ 1), k, &como) == -1);
	}
	/* solo ruido, medio minuto: nada, y ocupado casi nunca */
	{ uint32_t sm = 5; int oc = 0; modem_reinicia();
	  for (int b = 0; b < 3000; b++) { for (int i = 0; i < 120; i++) { sm = sm * 1664525u + 1013904223u; x[i] = (int16_t)((int32_t)(sm >> 19) - 4096); } modem_audio(DEC_APRS12, x, 120); oc += modem_ocupado(); }
	  V(!modem_cuenta.tramas && modem_saca(g, sizeof g) == 0 && oc < 150); }
	/* la misma trama por el CMX868 y por el procesador entra una vez, llegue antes la que llegue; por el mismo camino, dos */
	{ const int e = est_busca(&M.aprs.est, "EA7ZZM-9"); const uint16_t v0 = M.aprs.est.e[e].veces;
	  k = ax25_from_tnc2("EA7ZZM-9>APLJRT,WIDE1-1:!3631.00N/00612.00W>180/050Por los dos", f, sizeof f);
	  nx = aire_1200(f, k, FEC_AX25, 16, 0, 1, x, 60000); modem_reinicia();
	  V(mando_oida(&M, f, k) != 0);                                          /* primero el chip */
	  for (int i = 0; i < nx; i += 120) { modem_audio(DEC_APRS12, x + i, nx - i < 120 ? nx - i : 120); mando_tic(&M, 10, 0, 0); }
	  V(modem_cuenta.tramas == 1 && M.aprs.est.e[e].veces == v0 + 1);
	  mando_tic(&M, 40000, 0, 0);                                           /* medio minuto después, otra vez: primero el procesador */
	  f[k - 1] = 'z'; nx = aire_1200(f, k, FEC_AX25, 16, 0, 1, x, 60000);
	  for (int i = 0; i < nx; i += 120) { modem_audio(DEC_APRS12, x + i, nx - i < 120 ? nx - i : 120); mando_tic(&M, 10, 0, 0); }
	  V(modem_cuenta.tramas == 2 && M.aprs.est.e[e].veces == v0 + 2);
	  V(mando_oida(&M, f, k) == 0 && M.aprs.est.e[e].veces == v0 + 2);     /* y el chip después: ya estaba */
	  mando_tic(&M, MODEM_DOBLE_MS + 100, 0, 0);
	  f[k - 1] = 'y'; V(mando_oida(&M, f, k) != 0); mando_tic(&M, MODEM_DOBLE_MS + 100, 0, 0);     /* pasado el plazo, la del otro camino es otra trama */
	  nx = aire_1200(f, k, FEC_AX25, 16, 0, 1, x, 60000);
	  for (int i = 0; i < nx; i += 120) { modem_audio(DEC_APRS12, x + i, nx - i < 120 ? nx - i : 120); mando_tic(&M, 10, 0, 0); }
	  V(modem_cuenta.tramas == 3); }
	/* con otro módem puesto, ese audio no entra */
	nx = aire_1200(f, k, FEC_AX25, 16, 0, 1, x, 60000); modem_reinicia(); V(oye_audio(DEC_APRS48, x, nx) == 0 && oye_audio(DEC_APRS300, x, nx) == 0);
	mando_inicio(&M, 0, mem, 1, 3); modem_reinicia();
	/* el ajuste: en el grupo APRS, y de fábrica el de siempre */
	{ ajustes_t a; ajustes_fabrica(&a); char o[24]; V(a.modem == MODEM_1200); for (k = 0; k < n_ajustes && ajuste[k].id != AJ_MODEM; k++) { }
	  V(k < n_ajustes && ajuste[k].grupo == GR_APRS && ajuste[k].max == N_MODEM - 1); aj_pon(&a, 0, AJ_MODEM, MODEM_4800); V(aj_lee(&a, 0, AJ_MODEM) == MODEM_4800);
	  aj_valor(&a, 0, &ajuste[k], o, sizeof o); V(!strcmp(o, "FSK 4800"));
	  aj_pon(&a, 0, AJ_MODEM, MODEM_9600); aj_valor(&a, 0, &ajuste[k], o, sizeof o); V(!strcmp(o, "FSK 9600")); aj_pon(&a, 0, AJ_MODEM, MODEM_OFF); aj_valor(&a, 0, &ajuste[k], o, sizeof o); V(!strcmp(o, "Off"));
	  /* y la corrección de errores: AX.25 de fábrica, como el tracker y el DM-32, con sus mismos nombres */
	  V(a.fec == FEC_AX25); for (k = 0; k < n_ajustes && ajuste[k].id != AJ_FEC; k++) { }
	  V(k < n_ajustes && ajuste[k].grupo == GR_APRS && ajuste[k].max == FEC_N - 1);
	  { static const char *const nf[FEC_N] = { "AX.25", "FX.25 16", "FX.25 32", "FX.25 64", "IL2P+CRC" };
	    for (int i = 0; i < FEC_N; i++) { aj_pon(&a, 0, AJ_FEC, i); V(aj_lee(&a, 0, AJ_FEC) == i && a.fec == i); aj_valor(&a, 0, &ajuste[k], o, sizeof o); V(!strcmp(o, nf[i])); } }
	  aj_pon(&a, 0, AJ_FEC, FEC_N); V(a.fec == FEC_N - 1); }
}
static int cw_antes;
static int abajo_ms(int lat1, int lat2, int ms, int *flancos)   /* cuánto hay portadora en ese tiempo, de milisegundo en milisegundo */
{
	int t = 0;
	for (int i = 0; i < ms; i++) { const int e = mando_manipula(&M, 1, lat1, lat2) == CW_ABAJO; t += e; if (e && !cw_antes && flancos) ++*flancos; cw_antes = e; }
	return t;
}
static void suelta_y_espera(void) { for (int i = 0; i < 3000; i++) mando_manipula(&M, 1, 0, 0); cw_antes = 0; }
static void telegrafia(void)
{
	static const memoria_t mem[] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } } };
	int nf = 0, t;
	mando_inicio(&M, 0, mem, 1, 3);
	V(M.aj.cw.manip == CWK_STRAIGHT && M.aj.cw.wpm == 20 && M.aj.cw.peso == 2 && M.aj.cw.pausa == 1 && M.aj.cw.local == 2 && !M.aj.cw.practica && cw_pausa_ms(&M.aj.cw) == 800);
	V(vfo_poner(&M.vfo, 28030000u) && vfo_modo_poner(&M.vfo, M_CW) && vfo_ahora(&M.vfo)->modo == M_CW);
	/* con la TX cerrada no sale ni suena nada, y se dice por qué */
	V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx && M.cw.abajo && !M.cw.suena && !mando_tono(&M) && !strcmp(M.v.aviso, "TX LOCKED"));
	suelta_y_espera(); M.v.aviso[0] = 0; M.aviso_ms = 0;
	/* en práctica suena la nota de «CW pitch» y no sale nada, ni con la TX abierta */
	M.aj.cw.practica = 1; M.v.tx_abierta = 1;
	V(mando_manipula(&M, 1, 1, 0) == CW_RX && M.cw.suena == 2 && mando_tono(&M) == 700 && !M.v.aviso[0] && !M.cw.tx);
	M.aj.son.cw_tono = 10; V(mando_tono(&M) == 800); M.aj.son.cw_tono = 0; V(mando_tono(&M) == 300); M.aj.son.cw_tono = 8;
	M.aj.cw.local = 0; V(mando_manipula(&M, 1, 0, 1) == CW_RX && M.cw.suena == 2);         /* en práctica se oye aunque el tono local esté quitado */
	M.aj.cw.local = 3; V(mando_manipula(&M, 1, 0, 1) == CW_RX && M.cw.suena == 3);
	V(mando_manipula(&M, 1, 0, 0) == CW_RX && !M.cw.suena && !mando_tono(&M));
	M.aj.cw.practica = 0; M.aj.cw.local = 2;
	/* vertical, con la TX abierta: portadora mientras se aprieta cualquiera de las dos, y la pausa antes de volver a recibir */
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO && M.cw.tx && M.cw.suena == 2 && mando_tono(&M) == 700);
	V(mando_manipula(&M, 1, 0, 1) == CW_ABAJO && mando_manipula(&M, 1, 1, 1) == CW_ABAJO);
	t = 0; while (mando_manipula(&M, 1, 0, 0) == CW_ARRIBA && t < 5000) { V(!M.cw.suena && M.cw.tx); t++; }
	V(t == 799 || t == 800); V(!M.cw.tx && mando_manipula(&M, 1, 0, 0) == CW_RX);
	M.aj.cw.pausa = 4; V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); t = 0; while (mando_manipula(&M, 1, 0, 0) == CW_ARRIBA && t < 5000) t++;
	V(t == 1999 || t == 2000); M.aj.cw.pausa = 1;
	/* volver a manipular dentro de la pausa la empieza de nuevo */
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); for (int i = 0; i < 700; i++) V(mando_manipula(&M, 1, 0, 0) == CW_ARRIBA);
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); for (int i = 0; i < 700; i++) V(mando_manipula(&M, 1, 0, 0) == CW_ARRIBA);
	suelta_y_espera();
	M.aj.cw.local = 0; V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO && !M.cw.suena && !mando_tono(&M)); M.aj.cw.local = 2; suelta_y_espera();
	/* si la TX se cierra a medias, se corta ya, sin pausa */
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); M.v.tx_abierta = 0; V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx); M.v.tx_abierta = 1; suelta_y_espera();
	/* fuera del tramo de telegrafía: nada, y el motivo. El tramo es el mismo en las tres regiones */
	V(vfo_poner(&M.vfo, 28100000u)); M.v.aviso[0] = 0;
	V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.suena && !strcmp(M.v.aviso, "NO CW HERE")); suelta_y_espera();
	V(vfo_poner(&M.vfo, 10110000u) && vfo_ahora(&M.vfo)->modo == M_CW); M.v.aviso[0] = 0;        /* 30 m: la radio no emite ahí */
	V(mando_manipula(&M, 1, 1, 0) == CW_RX && !strcmp(M.v.aviso, "NO TX: RADIO")); suelta_y_espera();
	/* 2 m y 70 cm, por su plan: en el tramo de telegrafía sí; en las balizas y en la FM, no; 70 cm, hasta medir la radio, tampoco */
	V(vfo_poner(&M.vfo, 144050000u) && vfo_modo_poner(&M.vfo, M_CW) && mando_sintonia(&M).hz != 1); mando_tic(&M, 10, 0, 0);
	V(mando_sintonia(&M).hz == 144050000u && mando_sintonia(&M).modo == M_CW && receptor_de(144050000u, M_CW) == RX_BK4819);
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO && M.cw.tx); suelta_y_espera();
	V(vfo_poner(&M.vfo, 144450000u)); M.v.aviso[0] = 0; V(mando_manipula(&M, 1, 1, 0) == CW_RX && !strcmp(M.v.aviso, "NO CW HERE")); suelta_y_espera();
	V(vfo_poner(&M.vfo, 145500000u)); M.v.aviso[0] = 0; V(mando_manipula(&M, 1, 1, 0) == CW_RX && !strcmp(M.v.aviso, "NO CW HERE")); suelta_y_espera();
	V(vfo_poner(&M.vfo, 432050000u) && vfo_modo_poner(&M.vfo, M_CW)); M.v.aviso[0] = 0; V(mando_manipula(&M, 1, 1, 0) == CW_RX && !strcmp(M.v.aviso, "TX UNTESTED")); suelta_y_espera();
	V(vfo_poner(&M.vfo, 28030000u) && vfo_modo_poner(&M.vfo, M_CW));
	for (int r = 1; r <= 3; r++) { M.aj.region = (uint8_t)r; mando_tic(&M, 10, 0, 0); V(bandas_region_ahora() == r && M.v.region == r); V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); suelta_y_espera(); }
	M.aj.region = 0; mando_tic(&M, 10, 0, 0); V(bandas_region_ahora() == 1);
	/* yámbico A a 20 palabras por minuto: el punto dura 60 ms y la raya, 180; entre elementos, 60 */
	M.aj.cw.manip = CWK_IAMBIC_A; cw_config(&M.aj.cw);
	nf = 0; t = abajo_ms(1, 0, 1200, &nf); V(nf == 10 && t == 600);                 /* puntos seguidos: 60 sí, 60 no */
	suelta_y_espera(); nf = 0; t = abajo_ms(0, 1, 1200, &nf); V(nf == 5 && t == 900);       /* rayas: 180 sí, 60 no */
	suelta_y_espera(); nf = 0; t = abajo_ms(1, 1, 1200, &nf); V(nf == 7 && t == 780);       /* las dos apretadas: punto y raya alternados (360 ms el par) */
	suelta_y_espera(); nf = 0; t = abajo_ms(1, 0, 5, &nf) + abajo_ms(0, 0, 400, &nf); V(nf == 1 && t == 60);       /* un toque corto: el punto sale entero */
	M.aj.cw.palas = 1; suelta_y_espera(); nf = 0; t = abajo_ms(1, 0, 1200, &nf); V(nf == 5 && t == 900); M.aj.cw.palas = 0;          /* al revés: lateral 1, rayas */
	M.aj.cw.wpm = 10; cw_config(&M.aj.cw); suelta_y_espera(); nf = 0; t = abajo_ms(1, 0, 1200, &nf); V(nf == 5 && t == 600);       /* a 10: 120 ms */
	M.aj.cw.wpm = 20; M.aj.cw.peso = 5; cw_config(&M.aj.cw); suelta_y_espera(); nf = 0; t = abajo_ms(0, 1, 5, &nf) + abajo_ms(0, 0, 600, &nf); V(nf == 1 && t == 240);     /* peso 4,0 */
	M.aj.cw.peso = 2; M.aj.cw.wpm = 200; cw_config(&M.aj.cw); suelta_y_espera(); nf = 0; t = abajo_ms(1, 0, 400, &nf); V(nf == 5 && t == 200);     /* un ajuste dañado no pasa de 30 */
	M.aj.cw.wpm = 20;
	/* yámbico B: al soltar las dos a medio elemento, sale uno más, el contrario */
	M.aj.cw.manip = CWK_IAMBIC_B; cw_config(&M.aj.cw); suelta_y_espera();
	nf = 0; t = abajo_ms(1, 1, 30, &nf) + abajo_ms(0, 0, 800, &nf); V(nf == 2 && t == 240);
	M.aj.cw.manip = CWK_IAMBIC_A; cw_config(&M.aj.cw); suelta_y_espera();
	nf = 0; t = abajo_ms(1, 1, 30, &nf) + abajo_ms(0, 0, 800, &nf); V(nf == 1 && t == 60);
	/* las laterales, en telegrafía, no hacen su función; la PTT no manipula y lo dice; la de alarma sigue siendo la suya */
	M.aj.cw.manip = CWK_STRAIGHT; cw_config(&M.aj.cw); suelta_y_espera();
	{ const uint8_t act = M.vfo.activo; const uint32_t hz = vfo_ahora(&M.vfo)->hz;
	  pulsa("x"); V(M.vfo.activo == act && vfo_ahora(&M.vfo)->modo == M_CW); pulsa("y"); V(vfo_ahora(&M.vfo)->modo == M_CW && vfo_ahora(&M.vfo)->hz == hz); pulsa("!x!y"); V(vfo_ahora(&M.vfo)->hz == hz); EN(P_OPERACION); }
	M.v.aviso[0] = 0; mando_ptt(&M); V(!strcmp(M.v.aviso, "CW: KEY WITH SIDE 1 / 2"));
	/* sin manipulador (la RT-880G, solo recepción): las laterales siguen con lo suyo y se sale de CW con la lateral 2 */
	M.sin_manipulador = 1; M.v.aviso[0] = 0; mando_ptt(&M); V(strcmp(M.v.aviso, "CW: KEY WITH SIDE 1 / 2"));
	V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx && !M.cw.abajo);
	pulsa("y"); EN(P_FM); pulsa("y"); EN(P_OPERACION); mando_tic(&M, 10, 0, 0); V(vfo_ahora(&M.vfo)->modo == M_CW);     /* la lateral 2 abre y cierra la radio comercial */
	pulsa("*"); V(vfo_ahora(&M.vfo)->modo != M_CW); V(vfo_modo_poner(&M.vfo, M_CW)); M.sin_manipulador = 0;
	/* luz: con Backlight 5 s, a los 6 s se apaga; la primera tecla solo la enciende; el teclado va con la pantalla */
	M.aj.luz = 1; M.aj.luz_teclas = 2; mando_tic(&M, 4000, 0, 0); V(mando_luz(&M) && mando_luz_teclas(&M));
	mando_tic(&M, 2000, 0, 0); V(!mando_luz(&M) && !mando_luz_teclas(&M));
	{ const uint8_t md = vfo_ahora(&M.vfo)->modo; pulsa("*"); V(mando_luz(&M) && vfo_ahora(&M.vfo)->modo == md); pulsa("*"); V(vfo_ahora(&M.vfo)->modo != md); V(vfo_modo_poner(&M.vfo, (modo_t)md)); }
	M.aj.luz_teclas = 1; mando_tic(&M, 9000, 0, 0); V(!mando_luz(&M) && mando_luz_teclas(&M)); M.aj.luz_teclas = 0; V(!mando_luz_teclas(&M));
	/* SCAN: ▲ mantenida empieza; para con señal y sigue 2 s después; las repeticiones de la misma pulsación no lo paran;
	 * otra tecla, sí, sin hacer nada más; con Squelch 0 no empieza */
	M.aj.luz = 0;
	{ const canal_t antes = *vfo_ahora(&M.vfo);
	  V(vfo_modo_poner(&M.vfo, M_FM)); V(vfo_poner(&M.vfo, 145000000u)); vfo_ahora(&M.vfo)->paso = 12500; mando_tic(&M, 10, 0, 0);
	  mando_senal(&M, -120, 0);
	  mando_tecla(&M, (pulsa_t){ T_SUBE, G_PASO }); V(vfo_ahora(&M.vfo)->hz == 145012500u);
	  mando_tic(&M, 100, 0, 0); mando_tecla(&M, (pulsa_t){ T_SUBE, G_LARGA }); V(M.scan.dir == 1 && !strcmp(M.v.aviso, "SCAN UP"));
	  mando_tic(&M, 100, 0, 0); mando_tecla(&M, (pulsa_t){ T_SUBE, G_PASO }); V(M.scan.dir == 1);      /* aún apretada */
	  for (int i = 0; i < 20; i++) { mando_tic(&M, 50, 0, 0); }
	  const uint32_t f1 = vfo_ahora(&M.vfo)->hz; V(f1 > 145025000u && f1 <= 145100000u);
	  mando_senal(&M, -80, 1); for (int i = 0; i < 40; i++) { mando_tic(&M, 50, 0, 0); }
	  const uint32_t f2 = vfo_ahora(&M.vfo)->hz; V(M.scan.parada && f2 - f1 <= 12500u && !strcmp(M.v.aviso, "SCAN: BUSY"));
	  mando_senal(&M, -120, 0); for (int i = 0; i < 30; i++) { mando_tic(&M, 50, 0, 0); } V(vfo_ahora(&M.vfo)->hz == f2 && M.scan.parada);    /* 1,5 s: espera */
	  for (int i = 0; i < 12; i++) { mando_tic(&M, 50, 0, 0); } V(!M.scan.parada && vfo_ahora(&M.vfo)->hz > f2);
	  const uint8_t md = vfo_ahora(&M.vfo)->modo; pulsa("*"); V(!M.scan.dir && vfo_ahora(&M.vfo)->modo == md && !strcmp(M.v.aviso, "SCAN STOP"));
	  mando_tic(&M, 500, 0, 0); mando_tecla(&M, (pulsa_t){ T_BAJA, G_LARGA }); V(M.scan.dir == -1);
	  mando_tic(&M, 500, 0, 0); { const uint32_t f = vfo_ahora(&M.vfo)->hz; mando_tecla(&M, (pulsa_t){ T_BAJA, G_PASO }); V(!M.scan.dir && vfo_ahora(&M.vfo)->hz == f); }     /* otra pulsación de ▼: para */
	  M.aj.son.sql = 0; mando_tic(&M, 500, 0, 0); mando_tecla(&M, (pulsa_t){ T_SUBE, G_LARGA }); V(!M.scan.dir && !strcmp(M.v.aviso, "SCAN: SET SQUELCH")); M.aj.son.sql = 4;
	  pulsa("O"); mando_tic(&M, 500, 0, 0); mando_tecla(&M, (pulsa_t){ T_SUBE, G_LARGA }); V(!M.scan.dir); pulsa("!B"); EN(P_OPERACION);
	  *vfo_ahora(&M.vfo) = antes; mando_tic(&M, 10, 0, 0); }
	/* ARS: desplazamiento de repetidor por la región, solo al cambiar de frecuencia; apagado o en MR, nada */
	{ const canal_t antes = *vfo_ahora(&M.vfo); const uint8_t reg = M.aj.region; canal_t *c = vfo_ahora(&M.vfo);
	  V(vfo_modo_poner(&M.vfo, M_FM)); M.aj.region = 1; mando_tic(&M, 10, 0, 0);
	  V(vfo_poner(&M.vfo, 145600000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == -600000);
	  c->desplaza = 0; mando_tic(&M, 10, 0, 0); V(c->desplaza == 0);          /* puesto a mano: se respeta */
	  V(vfo_poner(&M.vfo, 438725000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == -7600000);
	  V(vfo_poner(&M.vfo, 145500000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == 0);
	  V(vfo_poner(&M.vfo, 29640000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == -100000);
	  M.aj.region = 2; mando_tic(&M, 10, 0, 0);
	  V(vfo_poner(&M.vfo, 147120000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == 600000);
	  V(vfo_poner(&M.vfo, 146940000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == -600000);
	  V(vfo_poner(&M.vfo, 444100000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == 5000000);
	  V(vfo_poner(&M.vfo, 145600000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == 0);      /* en R2, 145,6 no es salida */
	  M.aj.ars = 0; V(vfo_poner(&M.vfo, 147120000u)); mando_tic(&M, 10, 0, 0); V(c->desplaza == 0); M.aj.ars = 1;
	  M.aj.region = reg; *vfo_ahora(&M.vfo) = antes; mando_tic(&M, 10, 0, 0); }
	M.aj.luz = 0; mando_tic(&M, 600000, 0, 0); V(mando_luz(&M)); pulsa("O"); pulsa("!B"); EN(P_OPERACION);
	/* al salir de Operación, al bloquear o al cambiar de modo, se suelta todo aunque la tecla siga apretada */
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); pulsa("!O"); V(M.v.cual != P_OPERACION); V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx && !M.cw.abajo && !mando_tono(&M));
	pulsa("!B"); EN(P_OPERACION); V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); M.v.bloqueo = 1; V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx); M.v.bloqueo = 0;
	V(mando_manipula(&M, 1, 1, 0) == CW_ABAJO); V(vfo_modo_poner(&M.vfo, M_USB)); V(mando_manipula(&M, 1, 1, 0) == CW_RX && !M.cw.tx);
	M.v.aviso[0] = 0; mando_ptt(&M); V(strcmp(M.v.aviso, "CW: KEY WITH SIDE 1 / 2"));
	pulsa("x"); V(M.vfo.activo == 1); pulsa("x");           /* fuera de la telegrafía, la lateral 1 vuelve a ser A/B */
	/* a ciegas: haya lo que haya en el VFO y en los ajustes, solo hay portadora en telegrafía, dentro de su tramo y con la TX abierta */
	uint32_t z = 12345; int malo = 0, portadoras = 0;
	for (int i = 0; i < 60000; i++) {
		z = z * 1664525u + 1013904223u;
		if (z >> 28 == 0) { vfo_poner(&M.vfo, (z >> 3 & 1 ? 143900000u : 27900000u) + (z >> 8) % 400000u); vfo_modo_poner(&M.vfo, (modo_t)((z >> 4) % N_MODOS)); }
		if (z >> 27 == 3) { M.aj.cw.manip = (uint8_t)(z >> 3 & 3); M.aj.cw.practica = (uint8_t)(z >> 5 & 1); M.aj.cw.palas = (uint8_t)(z >> 6); M.aj.cw.peso = (uint8_t)(z >> 7); M.aj.cw.pausa = (uint8_t)(z >> 9); cw_config(&M.aj.cw); }
		if (z >> 26 == 9) M.v.tx_abierta ^= 1;
		if (z >> 25 == 21) { M.aj.region = (uint8_t)(z >> 10 & 3); mando_tic(&M, 1, 0, 0); }
		const cw_estado_t e = mando_manipula(&M, 1 + (z >> 12 & 7), z >> 16 & 1, z >> 17 & 1);
		const canal_t *c = vfo_ahora(&M.vfo);
		const int tramo = (c->hz >= 28000100u && c->hz <= 28070000u) || (c->hz >= 144000100u && c->hz < (bandas_region_ahora() == 1 ? 144400000u : bandas_region_ahora() == 2 ? 144360000u : 148000000u));
		if (e != CW_RX && !(M.v.tx_abierta && !M.aj.cw.practica && c->modo == M_CW && tramo)) malo++;
		portadoras += e == CW_ABAJO;
		if (e == CW_ABAJO && !M.cw.tx) malo++;
		if (M.cw.suena > 3) malo++;
	}
	V(!malo); V(portadoras > 100);         /* y la prueba no pasa por no emitir nunca */
	M.v.tx_abierta = 0; M.aj.region = 0; cw_suelta(&M.cw); mando_inicio(&M, 0, mem, 1, 3); V(bandas_region_ahora() == 1);
	/* la región, sin ponerla a mano: la de la posición (la fija o la del GPS) y, sin ninguna, la del huso horario */
	V(mando_region(&M) == 1);
	M.aj.bcn.a_mano = 1; M.aj.bcn.lat_e5 = 4071000; M.aj.bcn.lon_e5 = -7400000; V(mando_region(&M) == 2);          /* Nueva York */
	mando_tic(&M, 10, 0, 0); V(bandas_region_ahora() == 2 && M.v.region == 2 && banda_de(147000000) >= 0);
	M.aj.bcn.lat_e5 = 3568000; M.aj.bcn.lon_e5 = 13969000; V(mando_region(&M) == 3);                                 /* Tokio */
	M.aj.bcn.lat_e5 = -3390000; M.aj.bcn.lon_e5 = 15120000; V(mando_region(&M) == 3);                                /* Sídney */
	M.aj.bcn.lat_e5 = 3640000; M.aj.bcn.lon_e5 = -630000; V(mando_region(&M) == 1);                                  /* Cádiz */
	M.aj.region = 2; V(mando_region(&M) == 2); M.aj.region = 9; V(mando_region(&M) == 1);                            /* a mano manda; un valor dañado no cuenta */
	M.aj.region = 0; M.aj.bcn.a_mano = 0; mando_tic(&M, 10, 0, 0); V(bandas_region_ahora() == 1);
	/* los ajustes: los del manipulador, en el grupo CW y por orden alfabético; la región, en RADIO */
	{ const ajuste_t *jr = 0, *jw = 0, *jp = 0; char o[24]; uint8_t ix[32]; canal_t *c = vfo_ahora(&M.vfo);
	  for (int i = 0; i < n_ajustes; i++) { if (ajuste[i].id == AJ_REGION) jr = &ajuste[i]; if (ajuste[i].id == AJ_CW_WPM) jw = &ajuste[i]; if (ajuste[i].id == AJ_PASO) jp = &ajuste[i]; }
	  V(jr && jw && jp && jr->grupo == GR_RADIO && jw->grupo == GR_CW);
	  const int nc = aj_en_grupo(GR_CW, ix, sizeof ix); V(nc == 11);
	  for (int i = 1; i < nc; i++) V(strcasecmp(ajuste[ix[i - 1]].nombre, ajuste[ix[i]].nombre) < 0);
	  aj_valor(&M.aj, c, jr, o, sizeof o); V(!strcmp(o, "Auto: 1"));
	  aj_pon(&M.aj, c, AJ_REGION, 2); aj_valor(&M.aj, c, jr, o, sizeof o); V(!strcmp(o, "2") && M.aj.region == 2);
	  aj_pon(&M.aj, c, AJ_REGION, 4); V(M.aj.region == 2); aj_pon(&M.aj, c, AJ_REGION, 0); V(!M.aj.region);
	  aj_pon(&M.aj, c, AJ_CW_WPM, 9); V(M.aj.cw.wpm == 20); aj_pon(&M.aj, c, AJ_CW_WPM, 31); V(M.aj.cw.wpm == 20); aj_pon(&M.aj, c, AJ_CW_WPM, 25); V(M.aj.cw.wpm == 25);
	  aj_valor(&M.aj, c, jw, o, sizeof o); V(!strcmp(o, "25 WPM"));
	  aj_pon(&M.aj, c, AJ_CW_MANIP, 2); aj_pon(&M.aj, c, AJ_CW_PALAS, 1); aj_pon(&M.aj, c, AJ_CW_PESO, 6); aj_pon(&M.aj, c, AJ_CW_ACS, 1); aj_pon(&M.aj, c, AJ_CW_PAUSA, 4); aj_pon(&M.aj, c, AJ_CW_LOCAL, 3); aj_pon(&M.aj, c, AJ_CW_PRACT, 1);
	  V(M.aj.cw.manip == 2 && M.aj.cw.palas == 1 && M.aj.cw.peso == 6 && M.aj.cw.acs == 1 && M.aj.cw.pausa == 4 && M.aj.cw.local == 3 && M.aj.cw.practica == 1);
	  for (int id = AJ_CW_MANIP; id <= AJ_CW_PRACT; id++) V(aj_lee(&M.aj, c, id) == (&M.aj.cw.manip)[id - AJ_CW_MANIP]);
	  aj_pon(&M.aj, c, AJ_CW_MANIP, 3); aj_pon(&M.aj, c, AJ_CW_PESO, 7); aj_pon(&M.aj, c, AJ_CW_PAUSA, 5); V(M.aj.cw.manip == 2 && M.aj.cw.peso == 6 && M.aj.cw.pausa == 4);
	  /* el paso de 100 Hz, para sintonizar la telegrafía y la banda lateral */
	  aj_pon(&M.aj, c, AJ_PASO, 1); V(vfo_paso(c) == 100u); aj_valor(&M.aj, c, jp, o, sizeof o); V(!strcmp(o, "100 Hz"));
	  V(vfo_poner(&M.vfo, 28030000u) && vfo_modo_poner(&M.vfo, M_CW)); c = vfo_ahora(&M.vfo); c->fino = 0; vfo_girar(&M.vfo, 3); V(c->hz == 28030300u); vfo_girar(&M.vfo, -5); V(c->hz == 28029800u);
	  /* cada uno con el suyo: 10 Hz en banda lateral y telegrafía, y el de FM como estaba */
	  V(sizeof(canal_t) == 16);
	  c->paso = 12500; aj_pon(&M.aj, c, AJ_PASO, 0); V(vfo_paso(c) == 10u && c->paso == 12500u); aj_valor(&M.aj, c, jp, o, sizeof o); V(!strcmp(o, "10 Hz"));
	  vfo_girar(&M.vfo, 1); V(c->hz == 28029810u); vfo_modo_poner(&M.vfo, M_USB); V(vfo_paso(c) == 10u);
	  vfo_modo_poner(&M.vfo, M_FM); V(vfo_paso(c) == 12500u); vfo_modo_poner(&M.vfo, M_LSB); V(vfo_paso(c) == 10u);
	  for (int i = 0; i <= jp->max; i++) { aj_pon(&M.aj, c, AJ_PASO, i); V(aj_lee(&M.aj, c, AJ_PASO) == i); }
	  { vfo_guardado_t gv; aj_pon(&M.aj, c, AJ_PASO, 0); vfo_a_guardar(&M.vfo, &gv); static vfo_t w; vfo_inicio(&w, mem, 1); vfo_recupera(&w, &gv); V(vfo_paso(vfo_ahora(&w)) == 10u && vfo_ahora(&w)->paso == 12500u);
	    /* lo guardado por la 0.0.5 de antes: los 32 bits eran el paso */
	    canal_t v5 = *c; const uint32_t p5 = 12500; memcpy((char *)&v5 + 12, &p5, 4); V(v5.paso == 12500u && v5.fino == 0 && vfo_paso(&v5) == 100u); }
	  aj_pon(&M.aj, c, AJ_PASO, 1); vfo_modo_poner(&M.vfo, M_CW);
	  /* guardados: los de la versión anterior no valen (cambia el tamaño); los nuevos, sí */
	  ajustes_t g = M.aj; ajustes_sella(&g); V(ajustes_buenos(&g)); g.version = 5; ajustes_sella(&g); V(!ajustes_buenos(&g));
	  /* Freq trim: décimas de ppm, de −5,0 a +5,0 */
	  { const ajuste_t *jt = 0; for (int i = 0; i < n_ajustes; i++) if (ajuste[i].id == AJ_TRIM) jt = &ajuste[i];
	    V(jt && jt->grupo == GR_RADIO); aj_pon(&M.aj, c, AJ_TRIM, -2); aj_valor(&M.aj, c, jt, o, sizeof o); V(!strcmp(o, "-0.2 ppm"));
	    aj_pon(&M.aj, c, AJ_TRIM, 13); aj_valor(&M.aj, c, jt, o, sizeof o); V(!strcmp(o, "+1.3 ppm"));
	    aj_pon(&M.aj, c, AJ_TRIM, 0); aj_valor(&M.aj, c, jt, o, sizeof o); V(!strcmp(o, "0.0 ppm"));
	    aj_pon(&M.aj, c, AJ_TRIM, 50); V(M.aj.trim == 50); aj_pon(&M.aj, c, AJ_TRIM, 0); }
	  V(sizeof(ajustes_t) == 244); }
	mando_inicio(&M, 0, mem, 1, 3);
}
/* Ganancia (dB) del filtro de CW de adsp.c para un tono de f Hz a 8 kHz, ya asentado */
static double ganancia_cw(const sonido_t *s, double f)
{
	int16_t x[400]; double e = 0;
	adsp_set(ADSP_CLEAN); adsp_opts(0, 0); adsp_cw(s->cw_ancho, s->cw_tono); adsp_reset();
	for (int k = 0; k < 4; k++) {
		for (int i = 0; i < 400; i++) x[i] = (int16_t)(8000.0 * sin(2 * M_PI * f * (k * 400 + i) / 8000.0));
		adsp_run(x, 400, 1);
		if (k >= 2) for (int i = 0; i < 400; i++) e += (double)x[i] * x[i];
	}
	return 10.0 * log10(e / 800.0 / (8000.0 * 8000.0 / 2.0));
}
/* Cada opción de «CW filter» y «CW pitch» llega al filtro que dice: la nota en el centro y el ancho que pone */
static void filtro_cw(void)
{
	static const int ancho[6] = { 50, 100, 150, 250, 350, 500 };
	ajustes_t a; sonido_t s; char o[24];
	const ajuste_t *jw = 0, *jp = 0, *jd = 0;
	for (int i = 0; i < n_ajustes; i++) { if (ajuste[i].id == AJ_CW_ANCHO) jw = &ajuste[i]; if (ajuste[i].id == AJ_CW_TONO) jp = &ajuste[i]; if (ajuste[i].id == AJ_CW_DESP) jd = &ajuste[i]; }
	V(jw && jp && jd && jw->max == 5 && jp->max == 14 && jd->min == -6 && jd->max == 6);
	ajustes_fabrica(&a);
	for (int t = 0; t <= 14; t++) {
		a.son.cw_tono = (uint8_t)t; aj_valor(&a, 0, jp, o, sizeof o);
		char e[12]; snprintf(e, sizeof e, "%d Hz", 300 + 50 * t); V(!strcmp(o, e));
		for (int w = 0; w <= 5; w++) {
			a.son.cw_ancho = (uint8_t)w; sonido_de(&a, M_CW, 7030000u, &s);
			V(s.cw_nota == 300 + 50 * t);
			if (t == 0 || t == 8 || t == 14 || w == 0) {             /* la nota, en el centro del filtro */
				const double g0 = ganancia_cw(&s, s.cw_nota);
				V(g0 > -0.5 && g0 > ganancia_cw(&s, s.cw_nota - 20.0) && g0 > ganancia_cw(&s, s.cw_nota + 20.0));
			}
			if (t == 8) { aj_valor(&a, 0, jw, o, sizeof o); snprintf(e, sizeof e, "%d Hz", ancho[w]); V(!strcmp(o, e)); }
			if (t == 0 || t == 8 || t == 14) {                      /* el ancho a -3 dB es el del menú con cualquier nota (WAVE-X+ 2.1.26) */
				const double c = s.cw_nota;
				double lo = c, hi = c;
				while (ganancia_cw(&s, lo) > -3.0 && lo > 20) lo -= 2;
				while (ganancia_cw(&s, hi) > -3.0 && hi < 2000) hi += 2;
				V(fabs(hi - lo - ancho[w]) <= 0.03 * ancho[w] + 4);
			}
		}
	}
	a.son.cw_desp = 0; aj_valor(&a, 0, jd, o, sizeof o); V(!strcmp(o, "0 Hz"));
	aj_pon(&a, 0, AJ_CW_DESP, -6); aj_valor(&a, 0, jd, o, sizeof o); V(!strcmp(o, "-300 Hz"));
	aj_pon(&a, 0, AJ_CW_DESP, 2); aj_valor(&a, 0, jd, o, sizeof o); V(!strcmp(o, "+100 Hz") && aj_lee(&a, 0, AJ_CW_DESP) == 2);
	aj_pon(&a, 0, AJ_CW_DESP, 7); V(a.son.cw_desp == 2);            /* fuera de ±300 Hz no se acepta */
	aj_pon(&a, 0, AJ_CW_TONO, 15); aj_pon(&a, 0, AJ_CW_ANCHO, 6); V(a.son.cw_tono == 14 && a.son.cw_ancho == 5);
	ajustes_fabrica(&a); sonido_de(&a, M_CW, 7030000u, &s); V(s.cw_nota == 700 && s.cw_ancho == 0 && s.cw_tono == 0);     /* de fábrica: 250 Hz en 700 Hz */
	adsp_set(ADSP_OFF);
}
static void filtros(void)
{
	ajustes_t a; sonido_t s;
	ajustes_fabrica(&a);
	sonido_de(&a, M_FM, 145500000u, &s); V(s.altavoz && s.adsp == ADSP_CLEAN && s.banda == 0 && !s.agc && !s.blanker && !s.graves && !s.agudos);
	sonido_de(&a, M_CW, 7030000u, &s); V(s.banda == 1 && s.cw_ancho == 0 && s.cw_tono == 0 && s.cw_nota == 700 && !s.cw_desp);      /* 250 Hz y 700 Hz */
	sonido_de(&a, M_USB, 14200000u, &s); V(s.banda == 2 && s.si_ssb == 2);                                /* 3 kHz */
	sonido_de(&a, M_AM, 9500000u, &s); V(s.banda == 3 && s.si_am == 3);                                   /* 2 kHz */
	sonido_de(&a, M_APRS, 144800000u, &s); V(!s.altavoz && s.adsp == ADSP_OFF);
	sonido_de(&a, M_WFM, 98000000u, &s); V(!s.altavoz);
	a.son.am_aire = 1; a.son.agc = 1; a.son.nr = 2; a.son.notch = 1; a.son.blanker = 1; a.son.graves = 2; a.son.agudos = -4; a.son.cw_ancho = 1; a.son.cw_tono = 10; a.son.cw_desp = -3; a.son.am_oc = 6; a.son.ssb = 0;
	sonido_de(&a, M_AM, 121500000u, &s); V(s.banda == 4 && s.agc && s.adsp == ADSP_BOTH2 && s.blanker && s.graves == 6 && s.agudos == -12 && s.si_am == 0);
	sonido_de(&a, M_AM, 113000000u, &s); V(s.banda == 3);           /* un VOR no es un canal de voz de 8,33 kHz */
	a.son.am_aire = 2; sonido_de(&a, M_AM, 121500000u, &s); V(s.banda == 3); a.son.am_aire = 1;    /* «Factory» es ancho */
	sonido_de(&a, M_AM, 9500000u, &s); V(s.banda == 3);
	sonido_de(&a, M_FM, 145500000u, &s); V(!s.agc && s.adsp == ADSP_BOTH2);
	sonido_de(&a, M_CW, 7030000u, &s); V(s.cw_ancho == 2 && s.cw_tono == 10 && s.cw_nota == 800 && s.cw_desp == -150 && s.agc);     /* 100 Hz y 800 Hz */
	sonido_de(&a, M_LSB, 7100000u, &s); V(s.si_ssb == 4);                                                 /* 0,5 kHz */
	a.son.nr = 1; a.son.notch = 0; sonido_de(&a, M_FM, 145500000u, &s); V(s.adsp == ADSP_NR);
	/* del menú: cada lista, del más estrecho al más ancho */
	char o[24];
	for (int i = 0; i < n_ajustes; i++) if (ajuste[i].id == AJ_GRAVES) { aj_pon(&a, 0, AJ_GRAVES, -4); aj_valor(&a, 0, &ajuste[i], o, sizeof o); V(!strcmp(o, "-12 dB")); aj_pon(&a, 0, AJ_GRAVES, 0); aj_valor(&a, 0, &ajuste[i], o, sizeof o); V(!strcmp(o, "Flat")); aj_pon(&a, 0, AJ_GRAVES, 9); V(a.son.graves == 0); }
	for (int i = 0; i < n_ajustes; i++) if (ajuste[i].id == AJ_SQL) { aj_pon(&a, 0, AJ_SQL, 0); aj_valor(&a, 0, &ajuste[i], o, sizeof o); V(!strcmp(o, "Open")); aj_pon(&a, 0, AJ_SQL, 9); V(a.son.sql == 9 && aj_lee(&a, 0, AJ_SQL) == 9); }
	V(aj_del_canal(AJ_PASO) && aj_del_canal(AJ_TONO) && aj_del_canal(AJ_ANCHO) && aj_del_canal(AJ_DESPL) && !aj_del_canal(AJ_SQL) && !aj_del_canal(AJ_TEMA));
}

int main(void)
{
	balizas();      /* la primera: necesita el GPS recién encendido */
	bandas_y_tx(); vfos(); medidor(); lista(); correo(); teclado(); pantallas(); botonera(); configuracion(); manejo(); guardado(); satelites(); mapa_y_memoria(); alertas(); escuchar(); satelites(); socorro(); scope(); filtros(); filtro_cw(); modems(); telegrafia();
	printf("%d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}

uint32_t board_ticks(void) { return 0; }
