/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Simulador: da a leer sentencias NMEA inventadas (cerca de Cádiz) y guarda cada pantalla en PPM. Uso: captura carpeta */
#include <stdio.h>
#include <string.h>
#include "aprs_fmt.h"
#include "ax25.h"
#include "gps.h"
#include "pantalla.h"

static color_t pant[ALTO][ANCHO];
static void enviar(int x, int y, int w, int h, const color_t *p, int salto, void *c)
{
	(void)c;
	for (int j = 0; j < h; j++) memcpy(&pant[y + j][x], p + j * salto, (size_t)w * sizeof *p);
}
static void guardar(const char *dir, const char *n)
{
	char r[256];
	snprintf(r, sizeof r, "%s/%s.ppm", dir, n);
	FILE *f = fopen(r, "wb");
	if (!f) { perror(r); return; }
	fprintf(f, "P6 %d %d 255\n", ANCHO, ALTO);
	for (int y = 0; y < ALTO; y++) for (int x = 0; x < ANCHO; x++) {
		const color_t c = pant[y][x];
		const unsigned char b[3] = { (unsigned char)((c >> 11) * 255 / 31), (unsigned char)((c >> 5 & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31) };
		fwrite(b, 1, 3, f);
	}
	fclose(f);
}
static void nmea(const char *s)
{
	unsigned char x = 0;
	char l[128];
	for (const char *p = s; *p; p++) x ^= (unsigned char)*p;
	snprintf(l, sizeof l, "$%s*%02X\r\n", s, x);
	for (const char *p = l; *p; p++) gps_byte(*p);
}
static void segundo(int h, int m, int s, double lat, double lon, double nudos, double rumbo)    /* un segundo de GPS */
{
	char b[110];
	const int gl = (int)lat, gn = (int)-lon;
	const double ml = (lat - gl) * 60, mn = (-lon - gn) * 60;
	snprintf(b, sizeof b, "GNGGA,%02d%02d%02d.000,%02d%07.4f,N,%03d%07.4f,W,1,09,1.1,23.4,M,,M,,", h, m, s, gl, ml, gn, mn); nmea(b);
	nmea("GNGSA,A,3,03,06,11,14,19,22,,,,,,,1.9,1.1,1.5,1"); nmea("GNGSA,A,3,07,10,21,,,,,,,,,,1.9,1.1,1.5,4");
	nmea("GPGSV,2,1,08,03,41,123,38,06,62,045,44,11,18,210,31,14,55,300,42,1"); nmea("GPGSV,2,2,08,19,33,080,36,22,71,010,46,24,08,330,,31,12,160,19,1");
	nmea("BDGSV,1,1,04,07,48,095,35,10,39,200,33,21,60,310,41,34,15,020,22,1");
	snprintf(b, sizeof b, "GNRMC,%02d%02d%02d.000,A,%02d%07.4f,N,%03d%07.4f,W,%.1f,%.1f,251226,,,A,V", h, m, s, gl, ml, gn, mn, nudos, rumbo); nmea(b);
	gps_tick(1000);
}

int main(int argc, char **argv)
{
	const char *dir = argc > 1 ? argv[1] : ".";
	static const memoria_t mem[] = {
		{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u } },
		{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u } },
	};
	static vfo_t v;
	static aprs_t a;
	static refresco_t r;
	static vista_t w;
	bcn_cfg_t c = { .indicativo = "EA7JRS", .ssid = 7, .ruta = "WIDE1-1,WIDE2-1", .comentario = "RT-880G", .modo = BCN_TURNO, .cada_s = 600,
	                .turno_s = TURNO_AUTO, .formato = FMT_PLAIN, .hora = 1, .altitud = 1 };
	vfo_inicio(&v, mem, 2);
	vfo_ahora(&v)->tono = 885; vfo_ahora(&v)->hz = 145775000u; vfo_ahora(&v)->desplaza = -600000;
	aprs_inicio(&a, &c, 7);
	w.vfo = &v; w.aprs = &a; w.dbm = -79; w.abierto = 1; w.bateria = 82; w.huso = 1;
	strcpy(w.destino.nombre, "EA7RCC-10"); w.destino.lat_e5 = 3672300; w.destino.lon_e5 = -626100; w.destino.hay = 1;

	refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion_sin_gps");
	for (int i = 0; i < 30; i++) { segundo(14, 31, 20 + i, 36.5297 + i * 0.00005, -6.2924 + i * 0.00008, 12.4, 52.0); baliza_tic(&a.bcn, 1000, 1); }
	baliza_hecha(&a.bcn);
	for (int i = 0; i < 12; i++) { segundo(14, 32, i, 36.5312 + i * 0.00005, -6.2900 + i * 0.00008, 12.4, 52.0); baliza_tic(&a.bcn, 1000, 0); }
	r.valida = 0;
	uint32_t n = refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion");
	printf("pantalla entera %u bytes\n", (unsigned)n);
	segundo(14, 32, 13, 36.5319, -6.2889, 12.4, 52.0);
	n = refrescar(&r, pantalla, &w, enviar, 0); printf("un segundo más: %u bytes\n", (unsigned)n);
	w.dbm = -90; n = refrescar(&r, pantalla, &w, enviar, 0); printf("solo cambia la señal: %u bytes\n", (unsigned)n);
	n = refrescar(&r, pantalla, &w, enviar, 0); printf("nada cambia: %u bytes\n", (unsigned)n);
	w.dbm = -101; w.tx_abierta = 1;
	vfo_cambiar(&v); vfo_poner(&v, 7100000u);
	refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion_b_hf");
	vfo_cambiar(&v); vfo_mr(&v); vfo_tecla(&v, '4'); vfo_tecla(&v, '3'); vfo_tecla(&v, '3'); vfo_tecla(&v, '.');
	refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion_tecleo");
	vfo_tecla(&v, 'X');
	w.cual = P_BRUJULA; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "brujula");
	w.cual = P_GPS; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "gps");
	w.cual = P_RELOJ; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "reloj");
	w.cual = P_BALIZA; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "baliza");
	/* estaciones y mensajes: indicativos inventados con sufijo ZZ */
	static const struct { int t; const char *f; } aire[] = {
		{ 0, "EA7ZZA-9>APLJRT,WIDE1-1:!3640.12N/00608.40W>210/045/A=000180En ruta a Sevilla" },
		{ 40, "EA7ZZB-10>APRX29,WIDE2-2:!3643.30N\\00626.10W#PHG5360/Digi Chipiona" },
		{ 75, "EA7ZZC-13>APZWX1,EA7ZZB-10*,WIDE2-1:_12251430c225s012g018t057r001h72b10182" },
		{ 90, "EA7ZZC-13>APZWX1,EA7ZZB-10*,WIDE2-1:@251430z3627.60N/00612.30W_225/012g018t057r001h72b10182Estacion Conil" },
		{ 130, "EA7ZZD-8>APLJRT:!3630.40N/00621.80WY270/006/Velero Tramontana" },
		{ 150, "EA7ZZE>APDR16,TCPIP*:=3707.50N/00558.10W-QRV 145.500 FM" },
		{ 170, "EA7ZZB-10>APRX29:;146.94-R *111111z3645.00N/00604.00WrT088 -060 R40k" },
		{ 190, "EA7ZZF-7>APY05D:!3634.90N/00613.20W[/A=000340Senda del pinar" },
		{ 200, "EA7ZZF-7>APY05D::EA7JRS-7 :Buenas Manuel, me copias por aqui?{11" },
		{ 215, "EA7ZZA-9>APLJRT::EA7JRS-7 :Llego en 20 minutos al repetidor, esperame alli{4" },
		{ 220, "EA7ZZB-10>APRX29::BLN1     :Activacion REMER el domingo a las 10:00 local" },
	};
	int k = 0;
	uint8_t f[340], sale[256];
	for (int i = 0; i < 260; i++) {
		aprs_tic(&a, 1000, 0, sale, sizeof sale);
		while (k < (int)(sizeof aire / sizeof *aire) && aire[k].t == i) { const int n1 = ax25_from_tnc2(aire[k].f, f, sizeof f); if (!n1 || !aprs_oida(&a, f, n1)) printf("no entra: %s\n", aire[k].f); k++; }
		if (i == 225) { msj_leido(&a.msj, "EA7ZZF-7"); aprs_mensaje(&a, "EA7ZZF-7", "Si, 5 9 en directo. Estoy en el paseo de Cadiz"); }
		if (i == 240) aprs_mensaje(&a, "EA7ZZE", "QSY 145.500?");
		if (i == 226) { int q; char in[96]; while (msj_sale(&a.msj, a.s, in, sizeof in, &q)) msj_hecho(&a.msj, q, a.s); }
		if (i == 232) { const int n1 = ax25_from_tnc2("EA7ZZF-7>APY05D::EA7JRS-7 :ack08", f, sizeof f); aprs_oida(&a, f, n1); }
		if (i == 236) { const int n1 = ax25_from_tnc2("EA7ZZF-7>APY05D::EA7JRS-7 :Perfecto, 73!{12", f, sizeof f); aprs_oida(&a, f, n1); msj_leido(&a.msj, "EA7ZZF-7"); }
	}
	a.est.e[est_busca(&a.est, "EA7ZZA-9")].fl |= EST_FAV;
	w.cual = P_ESTACIONES; w.orden = ORD_DIST; w.sel = 1; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "estaciones");
	w.cual = P_FICHA; strcpy(w.con, "EA7ZZA-9"); w.boton = 0; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "ficha_movil");
	strcpy(w.con, "EA7ZZC-13"); w.boton = 1; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "ficha_meteo");
	w.cual = P_MENSAJES; w.sel = 0; w.boton = 0; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "mensajes");
	aprs_mensaje(&a, "EA7ZZF-7", "Nos vemos el domingo");
	w.cual = P_CHARLA; strcpy(w.con, "EA7ZZF-7"); refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "conversacion");
	static editor_t ed;
	editor_inicio(&ed, MSJ_LARGO, "Voy de camino, llego sobre las 11. Lle");
	ed.modo = ED_MINUS; editor_tecla(&ed, '8'); editor_tecla(&ed, '8'); editor_tecla(&ed, '8');
	w.ed = &ed; w.cual = P_ESCRIBIR; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "escribir");
	w.cual = P_RAPIDOS; w.sel = 2; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "rapidos");
	w.sel = 0; w.cual = P_ESTACIONES; w.orden = ORD_HORA; w.tema = TEMA_NOCHE; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "estaciones_noche");
	w.cual = P_OPERACION; w.tema = TEMA_CLARO; w.dbm = -48; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion_claro");
	w.tema = TEMA_NOCHE; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "operacion_noche");
	gps_tick(120000);       /* dos minutos sin GPS */
	w.tema = TEMA_OSCURO; w.cual = P_RELOJ; refrescar(&r, pantalla, &w, enviar, 0); guardar(dir, "reloj_sin_gps");
	return 0;
}
