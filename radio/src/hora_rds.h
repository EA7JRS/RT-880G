/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La hora de la radio comercial (RDS, grupo 4A) al reloj, cuando el GPS no ha dado ninguna. Las reglas son de gps.c
 * (WAVE-X+): el GPS manda siempre y la hora del RDS no pisa una del GPS; las balizas siguen queriendo la del GPS */
#pragma once
#include <stdbool.h>
bool hora_rds(void);            /* tras cada grupo RDS: true si acaba de poner el reloj */
