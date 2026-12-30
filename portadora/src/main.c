/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Portadora de calibración de la RT-880G: emite una portadora sin modular con el BK4819 A y el amplificador de
 * potencia APAGADO (polarización 0x36 = 0: unos pocos microvatios llegan a la toma), para medir con un SDR de
 * referencia (RSPdx-R2 con el LBE-1420) el error del cristal en ppm. Procedimiento: docs/CALIBRACION-CRISTAL.md
 * Por el cable, 115200 8N1:
 *   T<Hz>  portadora en esa frecuencia, solo en 144-146 y 430-440 MHz, como mucho 30 s
 *   X      parar (también al recibir cualquier otra cosa)
 * Al arrancar, y al acabar o fallar, todo queda en recepción apagada. */
#include "drivers.h"
#include "hal.h"
#include "util.h"

#ifndef PORT_VERSION
#define PORT_VERSION "dev"
#endif
#define MAX_MS 30000u

static void put(const char *s) { while (*s) uart_putc(*s++); }
static void nl(void) { put("\r\n"); }
static void line(const char *k, const char *v) { put(k); uart_putc('='); put(v); nl(); }
static void dec(uint32_t v) { char b[11]; int n = 0; do b[n++] = (char)('0' + v % 10u); while (v /= 10u); while (n) uart_putc(b[--n]); }
static void line_dec(const char *k, uint32_t v) { put(k); uart_putc('='); dec(v); nl(); }

static bool en_segmento(uint32_t hz) { return (hz >= 144000000u && hz <= 146000000u) || (hz >= 430000000u && hz <= 440000000u); }

static uint32_t tx_hz;
static void para(const char *por)
{
    bk_write(BK_A, 0x36, 0x007F);       /* el PA primero */
    bk_write(BK_A, 0x30, 0x0000);
    bk_write(BK_A, 0x33, 0x0000);
    bk_off(BK_A);
    if (tx_hz) { line("portadora", "parada"); line("motivo", por); }
    tx_hz = 0;
}
static bool sintetizador(void)          /* 0x0C bit 9: enganchado, tres lecturas seguidas */
{
    int seguidas = 0;
    for (int t = 0; t < 20; t++) { if (bk_read(BK_A, 0x0C) & 0x0200) { if (++seguidas >= 3) return true; } else seguidas = 0; delay_ms(1); }
    return false;
}
static void portadora(uint32_t hz)
{
    if (!en_segmento(hz)) { line("error", "solo 144-146 o 430-440 MHz"); return; }
    if (tx_hz) para("nueva orden");
    if (!bk_receive(hz)) { line("error", "el BK4819 no sintoniza"); para("error"); return; }
    /* de recepción a la portadora, como la secuencia segura de la ficha 03, con el PA de la placa sin polarizar */
    bk_write(BK_A, 0x30, 0x0000);
    bk_write(BK_A, 0x36, 0x007F);
    bk_write(BK_A, 0x33, hz >= 260000000u ? 0x0004 : 0x0008);
    delay_ms(10);
    bk_write(BK_A, 0x36, 0x0080);       /* PA del chip encendido, ganancia 0, polarización 0 */
    bk_write(BK_A, 0x30, 0xC1FA);
    delay_ms(1);
    const uint32_t f = hz / 10u;
    const bool ok = sintetizador() && bk_read(BK_A, 0x36) == 0x0080 && bk_read(BK_A, 0x30) == 0xC1FA &&
                    bk_read(BK_A, 0x38) == (uint16_t)f && bk_read(BK_A, 0x39) == (uint16_t)(f >> 16);
    if (!ok) { tx_hz = hz; para("el sintetizador no engancha o un registro no cuadra"); return; }
    tx_hz = hz;
    line("portadora", "si");
    line_dec("hz", hz);
    line("pa", "apagado (0x36=0080)");
    line_dec("max_s", MAX_MS / 1000u);
}

int main(void)
{
    hal_init();
    bk_pins();
    bk_off(BK_A);
    bk_off(BK_B);
    pin_output(P_ANT_RELAY, false, false);
    pin_output(P_AUDIO_SRC, false, false);
    pin_output(P_KEY_LIGHT, true, false);
    nl();
    put("# RT-880G PORTADORA DE CALIBRACION " PORT_VERSION ". PA apagado. T<Hz> (144-146, 430-440 MHz, 30 s) X parar"); nl();
    put("LISTO"); nl();
    char cmd[16];
    unsigned n = 0;
    uint32_t t_tx = 0, t_luz = cycles();
    bool luz = true;
    for (;;) {
        wdt_feed();
        if (tx_hz && cycles() - t_tx > MAX_MS / 1000u * 1000000u * cycles_per_us()) para("30 s");
        if (cycles() - t_luz > (tx_hz ? 100000u : 500000u) * cycles_per_us()) {       /* la luz parpadea deprisa emitiendo */
            t_luz = cycles(); luz = !luz; pin_write(P_KEY_LIGHT, luz);
        }
        const int c = uart_getc();
        if (c < 0) continue;
        if (tx_hz && c != '\r' && c != '\n' && c != 'T' && (c < '0' || c > '9')) { para("orden"); n = 0; }
        if (c == '\r' || c == '\n') {
            cmd[n] = 0;
            uint32_t hz;
            if (cmd[0] == 'T' && parse_u32(cmd + 1, &hz)) { portadora(hz); t_tx = cycles(); }
            else if (cmd[0] == 'X' || !n) para("X");
            else line("error", "T<Hz> o X");
            if (n) { put("LISTO"); nl(); }
            n = 0;
        } else if (n < sizeof cmd - 1) cmd[n++] = (char)c;
    }
}
