/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El corrector de reloj: cuenta de muestras, fidelidad del tono, extremos y cambio en marcha. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/reloj_audio.h"

static int fallos, pruebas;
#define COMPRUEBA(c, ...) do { pruebas++; if (!(c)) { fallos++; printf("FALLA: " __VA_ARGS__); puts(""); } } while (0)
#define PI 3.14159265358979323846

static int16_t sal[200000]; static int ns;
static void guarda(const int16_t *x, int n) { for (int i = 0; i < n && ns < 200000; i++) sal[ns++] = x[i]; }

int main(void)
{
    static int16_t ent[80000];
    reloj_audio_t r;
    for (int ppm = -40000; ppm <= 40000; ppm += 5000) {
        const double fs = 8000 * (1 + ppm / 1e6);
        for (int i = 0; i < 80000; i++) ent[i] = 0;
        ns = 0; reloj_audio_inicio(&r, ppm);
        for (int i = 0; i < 80000; i += 80) reloj_audio_muestras(&r, ent + i, 80, guarda);
        COMPRUEBA(abs(ns - (int)lrint(80000 * 8000 / fs)) <= 2, "%d ppm: %d muestras", ppm, ns);
        for (double f = 300; f <= 2200; f += 950) {
            for (int i = 0; i < 80000; i++) ent[i] = (int16_t)lrint(16000 * sin(2 * PI * f * i / fs));
            ns = 0; reloj_audio_inicio(&r, ppm);
            reloj_audio_muestras(&r, ent, 80000, guarda);
            double a = 0, b = 0, e = 0; const int n = 72000;
            for (int i = 0; i < n; i++) { const double w = 2 * PI * f * i / 8000, v = sal[100 + i]; a += v * cos(w); b += v * sin(w); e += v * v; }
            const double tono = 2 * (a * a + b * b) / n / n, resto = e / n - tono, snr = 10 * log10(tono / (resto + 1e-9));
            COMPRUEBA(snr > (f < 400 ? 55 : f < 1300 ? 35 : 17), "%d ppm, %.0f Hz: %.1f dB", ppm, f, snr);
        }
    }
    /* escalón entre los extremos: satura, no da la vuelta */
    for (int i = 0; i < 8000; i++) ent[i] = i / 7 & 1 ? 32767 : -32768;
    ns = 0; reloj_audio_inicio(&r, 12345); reloj_audio_muestras(&r, ent, 8000, guarda);
    int raros = 0; for (int i = 20; i < ns - 20; i++) { int v = sal[i] < 0 ? -1 : 1, cerca = 0; for (int k = -2; k <= 2; k++) cerca |= (sal[i + k] < 0 ? -1 : 1) == v && k; raros += !cerca; }
    COMPRUEBA(!raros, "%d muestras sueltas", raros);
    /* fuera de rango: se recorta; cambiar en marcha no pierde muestras */
    reloj_audio_inicio(&r, 10000000); const uint32_t tope = r.paso; reloj_audio_ajustar(&r, RELOJ_AUDIO_MAX_PPM); COMPRUEBA(r.paso == tope, "recorte");
    for (int i = 0; i < 8000; i++) ent[i] = 1000;
    ns = 0; reloj_audio_inicio(&r, 0);
    for (int i = 0; i < 8000; i += 40) { reloj_audio_ajustar(&r, i % 80 ? 20000 : -20000); reloj_audio_muestras(&r, ent + i, 40, guarda); }
    int mal = 0; for (int i = 10; i < ns; i++) mal += sal[i] != 1000;
    COMPRUEBA(!mal && abs(ns - 8003) < 8, "cambio en marcha: %d, %d muestras", mal, ns);
    printf("reloj_audio: %d pruebas, %d fallos\n", pruebas, fallos);
    return fallos != 0;
}
