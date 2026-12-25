/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include <stdio.h>
#include <string.h>
#include "aprs_fmt.h"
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
	static vfo_t v; static baliza_t b; static vista_t w;
	bcn_cfg_t c = cfg(BCN_TURNO, 600);
	strcpy(c.comentario, "123456789012345678901234567890123456789012");
	vfo_inicio(&v, 0, 0); baliza_inicio(&b, &c, 1);
	w.vfo = &v; w.bcn = &b;
	uint32_t x = 7;
	for (int i = 0; i < 300; i++) {
		x = x * 1103515245u + 12345u;
		const unsigned a = x >> 12;
		w.cual = (uint8_t)(a % N_PANTALLAS); w.tema = (uint8_t)(a >> 3) % N_TEMAS; w.dbm = -(int)(a >> 5) % 160; w.bateria = (uint8_t)((a >> 7) % 101);
		w.tx_abierta = a >> 9 & 1; w.rumbo_arriba = a >> 10 & 1; w.huso = (int8_t)((int)(a % 27) - 12);
		w.destino.hay = 1; w.destino.lat_e5 = (int32_t)(a % 17000) * 1000 - 8500000; w.destino.lon_e5 = (int32_t)(a % 35000) * 1000 - 17500000; strcpy(w.destino.nombre, "EA7RCC-10");
		if (i % 3) gps_seg((int)(a % 86400), a % 300, a % 360); else gps_tick(a % 400000);
		vfo_tecla(&v, "0123456789.<EX"[a % 14]); vfo_banda(&v, 1); b.cfg.modo = (uint8_t)(a >> 4) % N_BCN;
		refrescar(&r, pantalla, &w, a_ram, A);
		r2.valida = 0; V(refrescar(&r2, pantalla, &w, a_ram, B) == ANCHO * ALTO * 2);
		V(!memcmp(A, B, sizeof A)); V(refrescar(&r, pantalla, &w, a_ram, A) == 0);
	}
}

int main(void)
{
	balizas();      /* la primera: necesita el GPS recién encendido */
	bandas_y_tx(); vfos(); medidor(); pantallas();
	printf("%d comprobaciones, %d fallos\n", n, mal);
	return mal != 0;
}
