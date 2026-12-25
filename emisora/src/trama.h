/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdint.h>
#define TOCALL "APZ880"         /* bloque experimental, sin registrar. El definitivo se pide a aprs-deviceid */
/* Una trama AX.25 UI sin FCS. 0 si la ruta está mal escrita o no cabe: a medias no se envía. */
int trama_arma(const char *indicativo, int ssid, const char *ruta, const char *destino, const char *info, int n, uint8_t *out, int max);
void trama_mio(const char *indicativo, int ssid, char out[10]);        /* "EA7JRS-7"; sin SSID, "EA7JRS" */
