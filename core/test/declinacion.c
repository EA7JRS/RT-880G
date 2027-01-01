/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La declinación del modelo mundial (geo.c) contra la publicada por ENAIRE en la AIP de España, GEN 2.8 (2025), y su
 * variación anual. La AIP da minutos de arco y no dice la fecha dentro del año: se toma la mitad */
#include "geo.h"
#include <math.h>
#include <stdio.h>
static const struct { const char *oaci; double la, lo, d, v; } A[] = {  /* grados (+ este) y minutos al año */
	{ "LEJR", 36.7447, -6.0600, -10 / 60., 9.4 }, { "LEZL", 37.4181, -5.8989, -2 / 60., 9.4 }, { "LEMG", 36.6750, -4.4992, 15 / 60., 9.1 },
	{ "LEMD", 40.4722, -3.5608, 35 / 60., 9.5 }, { "LEBL", 41.2969, 2.0783, 1 + 59 / 60., 8.9 }, { "LECO", 43.3019, -8.3772, -(1 + 9 / 60.), 10.6 },
	{ "LEPA", 39.5517, 2.7389, 2 + 6 / 60., 8.5 }, { "GCLP", 27.9319, -15.3867, -(3 + 28 / 60.), 9.6 }, { "GCTS", 28.0444, -16.5725, -(3 + 53 / 60.), 9.8 },
	{ "GCLA", 28.6264, -17.7556, -(4 + 17 / 60.), 9.9 }, { "LEAM", 36.8439, -2.3700, 56 / 60., 8.7 }, { "LEBB", 43.3011, -2.9106, 39 / 60., 9.9 },
};
int main(void)
{
	double peor = 0, peor_v = 0;
	for (unsigned i = 0; i < sizeof A / sizeof A[0]; i++) {
		const double d = wmm_declination(A[i].la, A[i].lo, 0.05, 2025.5), v = (wmm_declination(A[i].la, A[i].lo, 0.05, 2026.5) - d) * 60;
		printf("%s  AIP %+6.2f  WMM %+6.2f  dif %+5.2f   al ano AIP %4.1f'  WMM %4.1f'\n", A[i].oaci, A[i].d, d, d - A[i].d, A[i].v, v);
		if (fabs(d - A[i].d) > peor) peor = fabs(d - A[i].d);
		if (fabs(v - A[i].v) > peor_v) peor_v = fabs(v - A[i].v);
	}
	printf("declinacion: peor %.2f grados y %.1f' al ano\n", peor, peor_v);
	return peor > 0.25 || peor_v > 2.5;
}
