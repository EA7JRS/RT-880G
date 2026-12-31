/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Un paseo inventado: lo que diría el GPS cerca de Cádiz y lo que se oiría. Indicativos con sufijo ZZ. */
#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ax25.h"
#include "gps.h"
#include "mando.h"

static const memoria_t mem_demo[] = {
	{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } },
	{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u, 0 } },
	{ "CADIZ RPT", { 145775000u, -600000, 885, M_FM, 0, 12500u, 0 } },
};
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
static void nmea(const char *s)
{
	unsigned char x = 0;
	char l[128];
	for (const char *p = s; *p; p++) x ^= (unsigned char)*p;
	snprintf(l, sizeof l, "$%s*%02X\r\n", s, x);
	for (const char *p = l; *p; p++) gps_byte(*p);
}
static double alto_demo = 23.4;
static void segundo(int h, int m, int s, double lat, double lon, double nudos, double rumbo)    /* un segundo de GPS */
{
	char b[110];
	const int gl = (int)lat, gn = (int)-lon;
	const double ml = (lat - gl) * 60, mn = (-lon - gn) * 60;
	snprintf(b, sizeof b, "GNGGA,%02d%02d%02d.000,%02d%07.4f,N,%03d%07.4f,W,1,09,1.1,%.1f,M,,M,,", h, m, s, gl, ml, gn, mn, alto_demo); nmea(b);
	nmea("GNGSA,A,3,03,06,11,14,19,22,,,,,,,1.9,1.1,1.5,1"); nmea("GNGSA,A,3,07,10,21,,,,,,,,,,1.9,1.1,1.5,4");
	nmea("GPGSV,2,1,08,03,41,123,38,06,62,045,44,11,18,210,31,14,55,300,42,1"); nmea("GPGSV,2,2,08,19,33,080,36,22,71,010,46,24,08,330,,31,12,160,19,1");
	nmea("BDGSV,1,1,04,07,48,095,35,10,39,200,33,21,60,310,41,34,15,020,22,1");
	snprintf(b, sizeof b, "GNRMC,%02d%02d%02d.000,A,%02d%07.4f,N,%03d%07.4f,W,%.1f,%.1f,251226,,,A,V", h, m, s, gl, ml, gn, mn, nudos, rumbo); nmea(b);
	gps_tick(1000);
}


#include "mar.h"
