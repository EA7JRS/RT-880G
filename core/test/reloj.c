/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* ¿Cuánto error de reloj de muestreo aguanta cada decodificador?
 * La RT-880G no tiene cristal para el MCU: muestrea con un oscilador interno de ±1 a ±2,5 %.
 * Cada caso (-DCASO=n) toma el generador de señal de la prueba de WAVE-X+, estira o encoge el
 * audio, y mira si el mensaje sigue saliendo. Uso: reloj [aguante mínimo exigido, en %] */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/reloj_audio.h"

static double factor = 1;                       /* muestras de entrada por muestra de salida */
typedef void (*muestras_fn)(const int16_t *, int);
static int corregir; static reloj_audio_t corrector;   /* la corrección de src/reloj_audio.c, delante */
static double fase; static double h[4];
static void entregar(muestras_fn f, const int16_t *x, int n)
{
    if (corregir) reloj_audio_muestras(&corrector, x, n, f); else f(x, n);
}
static void estirar(muestras_fn f, const int16_t *x, int n)
{
    int16_t out[64]; int k = 0;
    for (int i = 0; i < n; i++) {
        h[0] = h[1]; h[1] = h[2]; h[2] = h[3]; h[3] = x[i];
        for (; fase < 1; fase += factor) {
            const double t = fase;
            double y = h[1] + 0.5 * t * (h[2] - h[0] + t * (2 * h[0] - 5 * h[1] + 4 * h[2] - h[3] + t * (3 * (h[1] - h[2]) + h[3] - h[0])));
            y = y > 32767 ? 32767 : y < -32768 ? -32768 : y;
            out[k++] = (int16_t)lrint(y);
            if (k == 64) { entregar(f, out, k); k = 0; }
        }
        fase -= 1;
    }
    if (k) entregar(f, out, k);
}

#define main prueba_original
#if CASO == 1
#define NOMBRE "APRS 1200"
#include "../wavexplus/src/afsk.h"
static void r_afsk(const int16_t *x, int n) { estirar(afsk_samples, x, n); }
#define afsk_samples r_afsk
#include "../wavexplus/tests/aprs_test.c"
static int caso(void)
{
    uint8_t f[330];
    const int n = ax25_from_tnc2("EA7JRS-9>APLJRT,WIDE1-1:!3631.80N/00617.00W>prueba", f, sizeof f);
    return n && over_air(f, n, FEC_AX25, 0.3, 0, 5) && over_air(f, n, FEC_AX25, 0.3, 1, 6);
}
#elif CASO == 2
#define NOMBRE "SAME"
#include "../wavexplus/src/same.h"
static void r_same(const int16_t *x, int n) { estirar(same_samples, x, n); }
#define same_samples r_same
#include "../wavexplus/tests/same_test.c"
static int caso(void)
{
    same_msg_t m; int eom = 0;
    return run("ZCZC-WXR-TOR-020103-020209+0030-1172221-KEAX/NWS-", 1500, 0, &m, &eom) && !strcmp(m.ev, "TOR");
}
#elif CASO == 3
#define NOMBRE "DSC / LSD"
#include "../wavexplus/src/dsc.h"
static void r_dsc(const int16_t *x, int n) { estirar(dsc_samples, x, n); }
#define dsc_samples r_dsc
#include "../wavexplus/tests/dsc_test.c"
static int caso(void)
{
    uint8_t s[64]; const int k = alert(s);
    dsc_start(); ndsc = 0;
    send(s, k, 1, 0.2, 1, 0, -1);
    return ndsc == 1 && dsc_list[0].c.valid && dsc_list[0].c.self == 224123456u;
}
#elif CASO == 4
#define NOMBRE "POCSAG 1200"
#include "../wavexplus/src/pocsag.h"
static void r_poc(const int16_t *x, int n) { estirar(pocsag_samples, x, n); }
#define pocsag_samples r_poc
#include "../wavexplus/tests/pocsag_test.c"
static int caso(void)
{
    build(1234560, "CQ CQ DE EA7JRS TEST");
    return run(1200, 0, 1500, 0) == 1 && !strcmp(pages[0].text, "CQ CQ DE EA7JRS TEST");
}
#elif CASO == 5
#define NOMBRE "Radiobaliza 406"
#include "../wavexplus/src/b406.h"
static void r_406(const int16_t *x, int n) { estirar(b406_samples, x, n); }
#define b406_samples r_406
#include "../wavexplus/tests/b406_test.c"
static int caso(void)
{
    uint8_t b[144]; b406_msg_t o;
    b406_build_mmsi(b, 224, 123456, 3611667, -535000, 1, 0);
    return air(b, 144, 20, 1000, 0, 3, &o) == 1 && !strcmp(o.hexid, "1C043C4800FFBFF");
}
#elif CASO == 6
#define NOMBRE "FSK 4800"
#include "../wavexplus/src/fsk48.h"
static void r_f48(const int16_t *x, int n) { estirar(fsk48_samples, x, n); }
#define fsk48_samples r_f48
#include "../wavexplus/tests/fsk48_test.c"
static int caso(void)
{
    uint8_t f[330];
    const int n = ax25_from_tnc2("EA7JRS-9>APLJRT:!3631.80N/00617.00W>prueba", f, sizeof f);
    const int ns = our_symbols(f, n, FEC_AX25, 200);
    return n && decode(syms, ns, 0, 6000, 0, 0, 300, 0.3, 0) == 1;
}
#elif CASO == 7
#define NOMBRE "Tono CTCSS"
#include "../wavexplus/src/tonefind.h"
static void r_ton(const int16_t *x, int n) { estirar(tonefind_samples, x, n); }
#define tonefind_samples r_ton
#include "../wavexplus/tests/tonefind_test.c"
static int caso(void)       /* todos: el peor par de tonos vecinos manda */
{
    for (int i = 1; i <= 50; i++) {
        make_ctcss(tonefind_ctcss[i] / 10.0, 1500, 3000, 200);
        run(3);
        if (tonefind.kind != 1 || tonefind.index != i) return 0;
    }
    return 1;
}
#elif CASO == 8 || CASO == 9
#include "../wavexplus/src/analog.h"
uint32_t board_ticks(void) { return 0; }
static unsigned azar = 1;
static double ruido(void) { double s = 0; for (int i = 0; i < 12; i++) { azar = azar * 1103515245u + 12345u; s += (azar >> 8 & 0xFFFF) / 65536.0; } return s - 6; }
static double fa, fb;
static void tono(double f1, double f2, double ms, double amp)
{
    int16_t x[64]; int n = (int)(ms * 8);
    while (n > 0) {
        const int k = n < 64 ? n : 64;
        for (int i = 0; i < k; i++) {
            fa += 2 * M_PI * f1 / 8000; fb += 2 * M_PI * f2 / 8000;
            x[i] = (int16_t)(amp * ((f1 > 0 ? sin(fa) : 0) + (f2 > 0 ? sin(fb) : 0)) + 300 * ruido());
        }
        estirar(an_samples, x, k); n -= k;
    }
}
#undef main
#if CASO == 8
#define NOMBRE "CW 20 ppm"
static int caso(void)
{
    static const char *const m[] = { "...-","...-","...-","", "-..",".","", ".",".-","--...",".---",".-.","...", "", ".-.-." };
    const double p = 60;
    an_clear(); an_cw_pitch(700);
    tono(0, 0, 500, 0);
    for (unsigned i = 0; i < sizeof m / sizeof *m; i++) {
        for (const char *c = m[i]; *c; c++) { tono(700, 0, *c == '-' ? 3 * p : p, 5000); tono(0, 0, p, 0); }
        tono(0, 0, *m[i] ? 2 * p : 4 * p, 0);
    }
    tono(0, 0, 1500, 0);
    return strstr(an_heard.cw, "DE EA7JRS") != 0;
}
#else
#define NOMBRE "DTMF"
static int caso(void)
{
    const char *t = "123A456B789C*0#D";
    an_clear();
    for (const char *c = t; *c; c++) { uint16_t l, a; if (!dtmf_pair(*c, &l, &a)) return 0; tono(l, a, 80, 4000); tono(0, 0, 80, 0); }
    return !strcmp(an_heard.dtmf, t);
}
#endif
#endif
#undef main

static double aguante(int signo, double hasta)
{
    double bien = -1;
    for (double e = 0; e <= hasta + 0.01; e += 0.25) {
        factor = 1 + signo * e / 100; fase = 0; memset(h, 0, sizeof h);
        /* factor > 1: el audio llega más corto, como con un reloj lento. Al corrector se le da el
         * error con un fallo de medida de 200 ppm. */
        reloj_audio_inicio(&corrector, (int32_t)lrint((1 / factor - 1) * 1e6) + 200);
        if (!caso()) break;
        bien = e;
    }
    return bien;
}
static void muestra(double menos, double mas)
{
    if (menos < 0 || mas < 0) printf("%22s", "no decodifica");
    else printf("   -%.2f a +%.2f %%   ", menos, mas);
}
int main(void)
{
    corregir = 0;
    const double a = aguante(1, 4), b = aguante(-1, 4);     /* reloj lento, reloj rápido */
    corregir = 1;
    const double c = aguante(1, 3), d = aguante(-1, 3);
    printf("%-16s", NOMBRE); muestra(a, b); printf(" | corregido"); muestra(c, d);
    const int bien = a >= 0 && b >= 0 && c >= 2.5 && d >= 2.5;
    puts(bien ? "" : "   FALLA");
    return !bien;
}
