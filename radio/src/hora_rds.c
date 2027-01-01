/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "hora_rds.h"
#include "gps.h"
#include "rds.h"

bool hora_rds(void)
{
	int a, me, d, h, mi, huso;
	if (!rds_ct(&a, &me, &d, &h, &mi, &huso)) return false;       /* rds.c la da cuando llegan dos minutos seguidos */
	(void)huso;                             /* la hora del RDS es UTC; el huso es el de los ajustes */
	return gps_set_time(GPS_TIME_RDS, a, me, d, h, mi, 0) != 0;
}
