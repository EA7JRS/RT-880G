/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Las mismas velocidades y giros por nuestro SmartBeaconing y por el de Dire Wolf (su función, sacada de su beacon.c al
 * compilar: aquí no se copia). Los umbrales de velocidad van en mph para él y en km/h para nosotros. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "baliza.h"
#include "gps.h"
#define G_UNKNOWN (-999999)
static struct { int sb_configured, sb_fast_speed_, sb_fast_rate, sb_slow_rate, sb_turn_time, sb_turn_angle, sb_turn_slope; float sb_fast_speed, sb_slow_speed; } cf, *g_misc_config_p = &cf;
static int g_tracker_debug_level;
#define text_color_set(x)
#define dw_printf(...)
#include "dw.inc"

int main(void)
{
	static const struct { int ls, l, rs, r, m, g, p; } sb[N_SB] = { { 1800, 5, 90, 100, 15, 30, 240 }, { 1800, 2, 180, 10, 30, 30, 60 },
		{ 1800, 4, 120, 30, 20, 25, 100 }, { 1800, 10, 90, 100, 15, 25, 240 }, { 1800, 2, 300, 25, 30, 20, 60 } };
	int peor_s = 0, peor_g = 0, casos = 0;
	gps.fix = 1;
	for (int k = 0; k < N_SB; k++) {
		cf.sb_fast_speed = (float)(sb[k].r / 1.609344); cf.sb_slow_speed = (float)(sb[k].l / 1.609344);
		cf.sb_fast_rate = sb[k].rs; cf.sb_slow_rate = sb[k].ls; cf.sb_turn_time = sb[k].m; cf.sb_turn_angle = sb[k].g; cf.sb_turn_slope = sb[k].p;
		for (int v = sb[k].l + 1; v < 200; v++) {
			bcn_cfg_t c = { .indicativo = "EA7JRS", .modo = BCN_SMART, .perfil = (uint8_t)k };
			baliza_t b;
			baliza_inicio(&b, &c, 1);
			b.primera = 1; b.desde_ms = 0;
			gps.speed_kmh10 = (uint16_t)(v * 10); gps.course10 = 0;
			const float mph = (float)(v / 1.609344);
			const int d = abs((int)baliza_falta_s(&b) - ((int)sb_calculate_next_time(1000, mph, 0, 1000, 0) - 1000));
			const int lim = (int)cf.sb_slow_rate;
			if ((int)baliza_falta_s(&b) < lim && d > peor_s) peor_s = d;            /* él no limita al ritmo lento; nosotros, sí */
			b.desde_ms = (uint32_t)sb[k].m * 1000u;
			int ng = 0, dg = 0;
			for (int g = 1; g <= 180 && (!ng || !dg); g++) {
				gps.course10 = (uint16_t)(g * 10);
				if (!ng && !baliza_falta_s(&b)) ng = g;
				if (!dg && sb_calculate_next_time(1000 + sb[k].m, mph, (float)g, 1000, 0) <= 1000 + sb[k].m) dg = g;
			}
			if (abs(ng - dg) > peor_g) peor_g = abs(ng - dg);
			casos++;
		}
	}
	printf("%d velocidades: diferencia máxima %d s en el intervalo y %d grados en el giro\n", casos, peor_s, peor_g);
	return peor_s > 2 || peor_g > 1;
}
