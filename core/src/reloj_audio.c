/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "reloj_audio.h"

#define UNO (1u << 24)

void reloj_audio_ajustar(reloj_audio_t *r, int32_t error_ppm)
{
    if (error_ppm > RELOJ_AUDIO_MAX_PPM) error_ppm = RELOJ_AUDIO_MAX_PPM;
    if (error_ppm < -RELOJ_AUDIO_MAX_PPM) error_ppm = -RELOJ_AUDIO_MAX_PPM;
    /* 2^24 / 10^6 = 16,777216: en Q8 es 4294,967, y 4295 yerra 8 ppm del propio error */
    r->paso = (uint32_t)((int32_t)UNO + (error_ppm * 4295) / 256);
}

void reloj_audio_inicio(reloj_audio_t *r, int32_t error_ppm)
{
    for (int i = 0; i < 4; i++) r->h[i] = 0;
    r->fase = 0;
    reloj_audio_ajustar(r, error_ppm);
}

/* Catmull-Rom entre h[1] y h[2]; t en Q14. Los coeficientes no caben en 16 bits:
 * se multiplica en 64 bits (una instrucción SMULL en el Cortex-M4). */
static int32_t entre(const int32_t *h, int32_t t)
{
    const int32_t c1 = h[2] - h[0];
    const int32_t c2 = 2 * h[0] - 5 * h[1] + 4 * h[2] - h[3];
    const int32_t c3 = 3 * (h[1] - h[2]) + h[3] - h[0];
    int32_t y = (int32_t)(((int64_t)c3 * t) >> 14) + c2;
    y = (int32_t)(((int64_t)y * t) >> 14) + c1;
    y = h[1] + (int32_t)(((int64_t)y * t) >> 15);
    return y > 32767 ? 32767 : y < -32768 ? -32768 : y;
}

void reloj_audio_muestras(reloj_audio_t *r, const int16_t *x, int n, reloj_audio_salida salida)
{
    int16_t out[32];
    int k = 0;
    for (int i = 0; i < n; i++) {
        r->h[0] = r->h[1]; r->h[1] = r->h[2]; r->h[2] = r->h[3]; r->h[3] = x[i];
        while (r->fase < UNO) {
            out[k++] = (int16_t)entre(r->h, (int32_t)(r->fase >> 10));
            r->fase += r->paso;
            if (k == 32) { salida(out, k); k = 0; }
        }
        r->fase -= UNO;
    }
    if (k) salida(out, k);
}
