/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "espurias.h"

/* dos cifras significativas, de abajo arriba, y la tabla de 10·log10(10..99) − 10 dB, en décimas y hacia arriba */
int db10_mw(uint32_t mw)
{
	static const uint8_t t[90] = { 0, 5, 8, 12, 15, 18, 21, 24, 26, 28, 31, 33, 35, 37, 39, 40, 42, 44, 45, 47, 48, 50, 51, 52, 54, 55, 56, 57, 58, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 70, 71, 72, 73, 74, 75, 75, 76, 77, 78, 78, 79, 80, 80, 81, 82, 82, 83, 84, 84, 85, 86, 86, 87, 87, 88, 89, 89, 90, 90, 91, 91, 92, 92, 93, 93, 94, 94, 95, 95, 96, 96, 97, 97, 98, 98, 99, 99, 100, 100 };
	if (!mw) return 0;
	if (mw < 10u) return (int)t[mw * 10u - 10u];
	int d = 100;
	while (mw >= 100u) { mw = (mw + 9u) / 10u; d += 100; }
	return d + t[mw - 10u];
}

int af_atenuacion_ddb(uint32_t f_hz, uint32_t mw)
{
	const int a = 430 + db10_mw(mw) - 300;      /* 43 + 10·log(P en W): mw → W son −30 dB */
	const int tope = f_hz < 30000000u ? 500 : 700;
	return a < tope ? a : tope;                  /* «lo que sea menos estricto»: la menor de las dos */
}

int af_filtro_ddb(uint32_t f_hz, uint32_t mw, int medido_ddbc)
{
	const int falta = af_atenuacion_ddb(f_hz, mw) + medido_ddbc;     /* medido negativo: −207 con 500 pedidos → 293 */
	return falta > 0 ? falta : 0;
}
