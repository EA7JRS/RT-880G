/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include "aprs.h"
#include "ax25.h"
#include "gps.h"
#include "pantalla.h"
#include "smeter.h"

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
	for (int i = 0; i < n_bandas; i++) {
		V(bandas[i].de < bandas[i].a && bandas[i].inicio >= bandas[i].de && bandas[i].inicio <= bandas[i].a);
		V(modo_vale(bandas[i].inicio, (modo_t)bandas[i].modo));
		V(banda_de(bandas[i].inicio) == i);
	}
	V(receptor_de(7100000, M_LSB) == RX_SI4732); V(receptor_de(145500000, M_FM) == RX_BK4819);
	V(receptor_de(145500000, M_USB) == RX_NINGUNO); V(receptor_de(98000000, M_WFM) == RX_SI4732);
	V(receptor_de(121500000, M_AM) == RX_BK4819); V(receptor_de(700000000, M_FM) == RX_NINGUNO);
	/* La señal entera dentro: a 12 kHz de ancho, el borde está 6 kHz más adentro */
	V(tx_permiso(145500000, 12000) == TX_SI); V(tx_permiso(144506000, 12000) == TX_SI); V(tx_permiso(144505999, 12000) == TX_SEGMENTO);
	V(tx_permiso(145994000, 12000) == TX_SI); V(tx_permiso(145994001, 12000) != TX_SI); V(tx_permiso(146000000, 12000) != TX_SI);
	V(tx_permiso(144300000, 12000) == TX_SEGMENTO); V(tx_permiso(146006001, 12000) == TX_FUERA);
	V(tx_permiso(29600000, 6000) == TX_SI); V(tx_permiso(29400000, 6000) == TX_SEGMENTO);
	V(tx_permiso(51510000, 12000) == TX_EQUIPO); V(tx_permiso(70200000, 12000) == TX_EQUIPO); V(tx_permiso(433500000, 12000) == TX_MEDIR);
	V(tx_permiso(432200000, 12000) == TX_SEGMENTO);
	V(tx_permiso(156800000, 12000) == TX_FUERA); V(tx_permiso(446006250, 12000) == TX_FUERA); V(tx_permiso(27065000, 6000) == TX_FUERA);
	V(tx_permiso(0, 12000) == TX_FUERA); V(tx_permiso(0xFFFFFFFFu, 12000) == TX_FUERA); V(tx_permiso(5, 12000) == TX_FUERA);
	/* Barrido: nunca se da permiso con parte de la señal fuera de 10 m o de 2 m */
	int fuera = 0;
	for (uint32_t f = 1000000; f < 1000000000u; f += 1250) if (tx_permiso(f, 12000) == TX_SI) {
		const uint32_t a = f - 6000, b = f + 6000;
		if (!((a >= 28000000 && b <= 29700000) || (a >= 144000000 && b <= 146000000))) fuera++;
	}
	V(fuera == 0);
}
static void vfos(void)
{
	static const memoria_t mem[2] = { { "UNO", { 144800000u, 0, 0, M_APRS, 0, 12500u } }, { "DOS", { 145600000u, -600000, 885, M_FM, 0, 12500u } } };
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
	for (int i = 0; i < n_bandas; i++) { vfo_banda(&v, 1); V(modo_vale(vfo_ahora(&v)->hz, (modo_t)vfo_ahora(&v)->modo)); }
	V(vfo_ahora(&v)->hz == 433500000);
	V(!vfo_modo_poner(&v, M_USB)); vfo_modo(&v, 1); V(vfo_ahora(&v)->modo == M_AM);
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
	V(aprs_mensaje(a, "EA1ZZZ", "nuestro"));
	V(a->est.n == N_EST && a->msj.n > 10);
}
static void lista(void)
{
	static aprs_t a;
	const bcn_cfg_t c = cfg(BCN_OFF, 600);
	uint8_t ix[N_EST];
	aprs_inicio(&a, &c, 5);
	V(oir(&a, "EA1ABC-9>APLJRT,WIDE1-1:!3600.00N/00600.00W>090/036") == APRS_ESTACION);
	V(a.est.n == 1 && a.est.e[0].vel > 60 && a.est.e[0].rumbo == 90 && !a.est.e[0].via[0]);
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
	w.vfo = &v; w.aprs = &b; w.ed = &ed;
	uint32_t x = 7;
	for (int i = 0; i < 700; i++) {
		x = x * 1103515245u + 12345u;
		const unsigned a = x >> 12;
		w.cual = (uint8_t)(a % N_PANTALLAS); w.tema = (uint8_t)(a >> 3) % N_TEMAS; w.dbm = -(int)(a >> 5) % 160; w.bateria = (uint8_t)((a >> 7) % 101);
		w.tx_abierta = a >> 9 & 1; w.rumbo_arriba = a >> 10 & 1; w.huso = (int8_t)((int)(a % 27) - 12);
		w.destino.hay = 1; w.destino.lat_e5 = (int32_t)(a % 17000) * 1000 - 8500000; w.destino.lon_e5 = (int32_t)(a % 35000) * 1000 - 17500000; strcpy(w.destino.nombre, "EA7RCC-10");
		if (i % 3) gps_seg((int)(a % 86400), a % 300, a % 360); else gps_tick(a % 400000);
		vfo_tecla(&v, "0123456789.<EX"[a % 14]); vfo_banda(&v, 1); b.bcn.cfg.modo = (uint8_t)(a >> 4) % N_BCN;
		w.sel = (uint8_t)(a % 40); w.orden = (uint8_t)(a >> 2) % N_ORD; w.boton = (uint8_t)(a >> 6) % 3; w.con_obj = a >> 11 & 1;
		if (a & 64) strcpy(w.con, b.est.e[a % b.est.n].call); else strcpy(w.con, b.msj.m[a % b.msj.n].con);
		editor_tecla(&ed, "0123456789*<"[a % 12]); b.s += a % 5000;
		refrescar(&r, pantalla, &w, a_ram, A);
		r2.valida = 0; V(refrescar(&r2, pantalla, &w, a_ram, B) == ANCHO * ALTO * 2);
		V(!memcmp(A, B, sizeof A)); V(refrescar(&r, pantalla, &w, a_ram, A) == 0);
	}
}

int main(void)
{
	balizas();      /* la primera: necesita el GPS recién encendido */
	bandas_y_tx(); vfos(); medidor(); lista(); correo(); teclado(); pantallas();
	printf("%d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
