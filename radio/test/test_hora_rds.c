/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La hora del RDS: entra cuando no hay otra, con su fecha; no pisa la del GPS; y no vale para las balizas */
#include "../src/hora_rds.h"
#include "gps.h"
#include "rds.h"
#include <stdio.h>
#include <string.h>
static int hechas, fallos;
#define V(c) do { hechas++; if (!(c)) { fallos++; printf("FALLA %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
/* grupo 4A: día juliano modificado (17 bits), hora y minuto UTC, y el desfase local en medias horas */
static void grupo_4a(uint32_t mjd, int h, int mi, int medias)
{
	const uint16_t b = (uint16_t)(4u << 12 | (mjd >> 15 & 3u)), c = (uint16_t)((mjd & 0x7FFFu) << 1 | (uint32_t)(h >> 4 & 1));
	const uint16_t d = (uint16_t)((h & 15) << 12 | mi << 6 | (medias < 0 ? 0x20 | -medias : medias));
	rds_group(0, 0xE21A, b, c, d);
}
int main(void)
{
	memset(&gps, 0, sizeof gps); rds_reset();
	V(!hora_rds());                                 /* sin grupos, nada */
	grupo_4a(61406, 19, 58, 2); V(!hora_rds());     /* 2027-01-01: un minuto solo no basta */
	grupo_4a(61406, 19, 59, 2); V(hora_rds());      /* el siguiente minuto: vale */
	V(gps.tod_ok && gps.have_time && gps.time_src == GPS_TIME_RDS);
	V(gps.hour == 19 && gps.minute == 59 && gps.second == 0 && gps.year == 27 && gps.month == 1 && gps.day == 1);
	V(!hora_rds());                                 /* una vez por hora recibida */
	grupo_4a(61406, 20, 0, 2); V(hora_rds() && gps.hour == 20 && gps.minute == 0);
	grupo_4a(61406, 7, 30, 2); V(!hora_rds() && gps.hour == 20);    /* un salto: no es el minuto siguiente, no se cree */
	/* con hora del GPS, la del RDS no entra */
	V(gps_set_time(GPS_TIME_GPS, 2027, 1, 1, 21, 15, 30)); rds_reset();
	grupo_4a(61406, 3, 10, 2); grupo_4a(61406, 3, 11, 2);
	V(!hora_rds() && gps.time_src == GPS_TIME_GPS && gps.hour == 21 && gps.minute == 15);
	/* una fecha imposible (día juliano de 1990): no entra */
	memset(&gps, 0, sizeof gps); rds_reset();
	grupo_4a(47892, 10, 0, 0); grupo_4a(47892, 10, 1, 0); V(!hora_rds() && !gps.tod_ok);
	printf("hora_rds: %d comprobaciones, %d fallos\n", hechas, fallos);
	return fallos != 0;
}
