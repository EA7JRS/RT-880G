/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Diagnóstico SOLO DE RECEPCIÓN de la RT-880G. Protocolo y uso: docs/DIAGNOSTICO.md */
#include "drivers.h"
#include "hal.h"
#include "regs.h"
#include "util.h"

#ifndef DIAG_VERSION
#define DIAG_VERSION "dev"
#endif

static uint16_t audio[2048];
static bool adc_ok;
static uint32_t rx_hz;
static bool plano;                      /* orden N: el audio del chip, sin filtros ni desénfasis */

/* ---- salida: líneas clave=valor ---- */
static void put(const char *s) { while (*s) uart_putc(*s++); }
static void nl(void) { put("\r\n"); }
static void key(const char *k) { put(k); uart_putc('='); }
static void line(const char *k, const char *v) { key(k); put(v); nl(); }
static void hex(uint32_t v, int digits)
{
    while (digits--) uart_putc("0123456789ABCDEF"[(v >> (4 * digits)) & 15u]);
}
static void dec(uint32_t v)
{
    char b[11]; int i = 10; b[10] = 0;
    do { b[--i] = (char)('0' + v % 10u); v /= 10u; } while (v);
    put(&b[i]);
}
static void line_dec(const char *k, uint32_t v) { key(k); dec(v); nl(); }
static void line_hex(const char *k, uint32_t v, int d) { key(k); hex(v, d); nl(); }
static void line_ok(const char *k, bool ok) { line(k, ok ? "si" : "NO"); }

/* ---- pruebas ---- */
static void receiver_off(void)
{
    pin_write(P_SPK_EN, false);
    line_ok("bk_a_apagado", bk_off(BK_A));
    pin_write(P_ANT_RELAY, false);
    rx_hz = 0;
}

static void test_mcu(void)
{
    line("version", DIAG_VERSION);
    line_hex("mcu_id", DEBUG_IDCODE, 8);
    line_dec("mcu_flash_kb", FLASH_SIZE_KB & 0xFFFFu);
    line_hex("reset_motivo", boot_info.crm_ctrlsts >> 24, 2);
    line_hex("reloj_heredado_ctrl", boot_info.crm_ctrl, 8);
    line_hex("reloj_heredado_cfg", boot_info.crm_cfg, 8);
    line_hex("reloj_heredado_misc1", boot_info.crm_misc1, 8);
    line_hex("reloj_piclks", boot_info.crm_piclks, 8);
    line_hex("bpdc", boot_info.crm_bpdc, 8);
    line_ok("reloj_8mhz", boot_info.clock_ok);
    line_dec("pila_libre", stack_free());
}

static void test_bk(void)
{
    static const char *const name[2][2] = {
        { "bk_a_presente", "bk_a_apagado" }, { "bk_b_presente", "bk_b_apagado" },
    };
    for (unsigned c = 0; c < 2; c++) {
        line_ok(name[c][1], bk_off((enum bk_chip)c));
        line_ok(name[c][0], bk_present((enum bk_chip)c));
    }
}

static void test_modem(void)
{
    static const char *const r[] = { "otro_modem", "no_responde", "bus_dudoso", "CMX868" };
    uint16_t st;
    pin_input(P_MODEM_SEL, PULL_UP);   delay_ms(1);
    const bool up = pin_read(P_MODEM_SEL);
    pin_input(P_MODEM_SEL, PULL_DOWN); delay_ms(1);
    const bool down = pin_read(P_MODEM_SEL);
    pin_input(P_MODEM_SEL, PULL_NONE); delay_ms(1);
    line("pb4", up != down ? "al_aire" : up ? "alto" : "bajo");
    if (up != down) { line("modem", "sin_probar"); return; }
    const enum cmx_result res = cmx_probe(&st);
    line("modem", r[res]);
    if (res != CMX_OTHER_MODEM) line_hex("modem_estado", st, 4);
}

static void test_si4732(void)
{
    static const char *const r[] = { "bus_bloqueado", "no_responde", "sin_respuesta_a_tiempo", "error", "si" };
    uint8_t v[8];
    const enum si_result res = si_probe(v);
    line("si4732", r[res]);
    if (res == SI_OK) {
        line_dec("si4732_pn", v[1]);
        key("si4732_fw"); uart_putc((char)(v[2] >= 32 && v[2] < 127 ? v[2] : '?')); uart_putc('.');
        uart_putc((char)(v[3] >= 32 && v[3] < 127 ? v[3] : '?')); nl();
        line_hex("si4732_respuesta", ((uint32_t)v[4] << 24) | ((uint32_t)v[5] << 16) | ((uint32_t)v[6] << 8) | v[7], 8);
    }
}

static void test_nor(void)
{
    uint8_t b[64];
    uint32_t crc = 0, sec;
    line_hex("flash_id", nor_id(), 6);
    line_hex("flash_estado", nor_status(), 6);
    if (nor_security_blank(&sec)) line("flash_zona_segura", "vacia");
    else { line("flash_zona_segura", "CON_DATOS"); line_hex("flash_zona_segura_crc32", sec, 8); }
    if (!nor_read(0, b, 1)) { line("calibracion", "no_se_lee"); return; }
    line("calibracion", b[0] == 0x9A ? "marca_9A" : "SIN_MARCA");
    for (uint32_t a = 0; a < 4096; a += sizeof b) {
        if (!nor_read(a, b, sizeof b)) { line("calibracion_crc32", "error"); return; }
        crc = crc32_update(crc, b, sizeof b);
    }
    line_hex("calibracion_crc32", crc, 8);   /* primeros 4096 bytes, como zlib */
}

static void test_nor_all(void)
{
    static uint8_t b[256];
    uint32_t crc = 0;
    put("# unos minutos"); nl();
    for (uint32_t a = 0; a < 0x400000u; a += sizeof b) {
        wdt_feed();
        if (!nor_read(a, b, sizeof b)) { line("flash_crc32", "error"); return; }
        crc = crc32_update(crc, b, sizeof b);
        if ((a & 0x3FFFFu) == 0x3FF00u) uart_putc('.');
        if (uart_getc() == 'q') { nl(); line("flash_crc32", "cancelado"); return; }
    }
    nl();
    line_hex("flash_crc32", crc, 8);
}

static void test_adc(void)
{
    const int bat = adc_ok ? adc_read(ADC_BATTERY) : -1;
    const int side = adc_ok ? adc_read(ADC_SIDE) : -1;
    line_ok("adc", adc_ok && bat >= 0 && side >= 0);
    if (bat >= 0) {
        line_dec("bateria_adc", (uint32_t)bat);
        line_dec("bateria_dV_aprox", (uint32_t)bat * 3u / 51u + 2u); /* fórmula de fábrica */
    }
    if (side >= 0) line_dec("laterales_adc", (uint32_t)side);
    line("lateral", side_key_name(side));
    line("ptt", pin_read(P_PTT) ? "suelta" : "pulsada");
}

static void test_gps(void)
{
    static const uint32_t bauds[] = { 9600, 38400, 115200, 4800 };
    static const char *const ant[] = { "sin_aviso", "OK", "ABIERTA", "EN_CORTO" };
    static struct nmea n;
    unsigned i;
    uint32_t err = 0, bytes = 0;
    for (i = 0; i < 4; i++) {
        nmea_init(&n);
        err = bytes = 0;
        gps_open(bauds[i]);
        /* 3 s: el módulo tarda en hablar tras darle tensión */
        for (unsigned ms = 0; ms < 3000; ms++) {
            const uint32_t t0 = cycles();
            wdt_feed();
            while (cycles() - t0 < 1000u * cycles_per_us()) {
                const int c = gps_getc(&err);
                if (c >= 0) { bytes++; nmea_byte(&n, (uint8_t)c); }
            }
        }
        if (n.good) break;
    }
    gps_close();
    line_ok("gps", n.good > 0);
    if (!n.good) { line_dec("gps_bytes", bytes); return; }
    line_dec("gps_baudios", bauds[i]);
    line_dec("gps_sentencias", n.good);
    line_dec("gps_erroneas", n.bad_sum + n.too_long + err);
    key("gps_origen");
    for (unsigned k = 0; k < n.n_talkers; k++) { put(n.talkers[k]); uart_putc(' '); }
    nl();
    line_dec("gps_a_la_vista", n.in_view);
    line_dec("gps_usados", n.used);
    line_dec("gps_calidad", n.fix);
    line("gps_antena", ant[n.antenna]);
}

static void live_keys(void)
{
    uint16_t last = 0;
    int last_side = -1000;
    bool last_ptt = false;
    put("# 20 s: pulsa las teclas de una en una"); nl();
    for (unsigned i = 0; i < 1000; i++) {
        delay_ms(20);
        const uint16_t m = keys_scan();
        if (m == keys_scan() && m != last) {
            key("tecla");
            for (unsigned b = 0; b < 16; b++) if (m >> b & 1u) { put(key_name(b)); uart_putc(' '); }
            nl();
            last = m;
        }
        const bool ptt = !pin_read(P_PTT);
        if (ptt != last_ptt) { line("ptt", ptt ? "pulsada (no transmite)" : "suelta"); last_ptt = ptt; }
        const int s = adc_ok ? adc_read(ADC_SIDE) : -1;
        if (s >= 0 && (s - last_side > 60 || last_side - s > 60)) {
            key("lateral"); put(side_key_name(s)); uart_putc(' '); dec((uint32_t)s); nl();
            last_side = s;
        }
        if (uart_getc() == 'q') break;
    }
}

static void show_rx(void)
{
    /* RSSI: 0,5 dB por unidad, 0 = -160 dBm; sin calibrar */
    const uint16_t r = bk_read(BK_A, 0x67) & 0x1FFu;
    line_dec("rx_hz", rx_hz);
    if (!rx_hz) return;
    key("rssi_dBm_sin_calibrar");
    if (r < 320) { uart_putc('-'); dec((320u - r) / 2u); } else dec((r - 320u) / 2u);
    nl();
    line_dec("ruido", bk_read(BK_A, 0x65) & 0x7Fu);
    line_dec("glitch", bk_read(BK_A, 0x63) & 0xFFu);
}

static void receive(const char *arg)
{
    uint32_t hz;
    uint16_t r; bool relay;
    if (!parse_u32(arg, &hz) || !rx_route(hz, &r, &relay)) {
        line("error", "frecuencia en Hz: 18-660 o 840-1300 MHz");
        return;
    }
    pin_write(P_SPK_EN, false);
    pin_write(P_AUDIO_SRC, false);
    const bool ok = bk_receive(hz);
    plano = false;                      /* bk_receive() repone los filtros */
    line_ok("recepcion", ok);
    rx_hz = ok ? hz : 0;
    delay_ms(200);
    if (ok) show_rx(); else receiver_off();
}

static void dump_registers(void)
{
    for (unsigned c = 0; c < 2; c++)
        for (unsigned r = 0; r < 0x80; r += 8) {
            put(c ? "bk_b_" : "bk_a_"); hex(r, 2); uart_putc('=');
            for (unsigned k = 0; k < 8; k++) { hex(bk_read((enum bk_chip)c, (uint8_t)(r + k)), 4); uart_putc(' '); }
            nl();
            wdt_feed();
        }
}

static void capture(const char *arg)
{
    uint32_t mode = 0, late;
    if (*arg && (!parse_u32(arg, &mode) || mode > 2)) { line("error", "P0, P1 o P2"); return; }
    if (!adc_ok) { line("pa5", "sin_adc"); return; }
    pin_analog(P_AUDIO_IN, (enum pull)mode);
    delay_ms(200);                      /* que se asiente el condensador de entrada */
    const bool ok = adc_capture(ADC_AUDIO, audio, 2048, &late);
    pin_analog(P_AUDIO_IN, PULL_NONE);
    if (!ok) { line("pa5", "error"); return; }
    const struct samples s = samples_stats(audio, 2048);
    line_dec("pa5_modo", mode);
    line_dec("pa5_rx_hz", rx_hz);
    line("pa5_audio", plano ? "plano" : "normal");
    line_dec("pa5_min", s.min);
    line_dec("pa5_max", s.max);
    line_dec("pa5_media", s.mean);
    line_dec("pa5_rms_x10", s.rms_x10);
    line_dec("pa5_recortadas", s.clipped);
    line_dec("pa5_retraso_max_us", late / cycles_per_us());
    line_dec("pa5_muestras", 2048);
    for (unsigned i = 0; i < 2048; i += 32) {
        put("pa5:"); hex(i, 3); uart_putc(':');
        for (unsigned k = 0; k < 32; k++) hex(audio[i + k], 3);
        nl();
        wdt_feed();
    }
    line_hex("pa5_crc32", crc32_update(0, (const uint8_t *)audio, sizeof audio), 8);
}

static void report(void)
{
    put("INICIO"); nl();
    test_mcu();
    test_bk();
    rx_hz = 0;
    test_modem();
    test_si4732();
    test_nor();
    test_adc();
    test_gps();
    line_dec("bloqueos", policy_blocked);
    put("FIN"); nl();
}

static void help(void)
{
    put("# DIAGNOSTICO RT-880G, SOLO RECEPCION. No puede transmitir.\r\n"
        "# I informe   K teclas   L pantalla   D registros BK4819   H CRC de la flash\r\n"
        "# F<Hz> recibir   S nivel   X parar   A0/A1 altavoz   Z0/Z1 audio del chip\r\n"
        "# N0/N1 audio normal / plano (sin filtros ni desenfasis del chip)\r\n"
        "# P0/P1/P2 capturar PA5 (sin polarizar / a positivo / a masa)   q cancelar\r\n");
}

static void execute(const char *s)
{
    const char *arg = s + 1;
    const bool alone = !*arg;
    switch (*s) {
    case 'I': if (alone) { report(); goto fin; } break;
    case 'K': if (alone) { live_keys(); goto fin; } break;
    case 'L': if (alone) { lcd_test(); line("pantalla", "barras_enviadas"); goto fin; } break;
    case 'D': if (alone) { dump_registers(); goto fin; } break;
    case 'H': if (alone) { test_nor_all(); goto fin; } break;
    case 'F': receive(arg); goto fin;
    case 'S': if (alone) { show_rx(); goto fin; } break;
    case 'X': if (alone) { receiver_off(); goto fin; } break;
    case 'A':
        if ((*arg == '0' || *arg == '1') && !arg[1]) {
            pin_write(P_SPK_EN, *arg == '1' && rx_hz);
            line("altavoz", *arg == '1' && rx_hz ? "encendido" : "apagado");
            goto fin;
        }
        break;
    case 'Z':
        if ((*arg == '0' || *arg == '1') && !arg[1] && rx_hz) {
            line_ok("audio_chip", bk_write(BK_A, 0x47, *arg == '1' ? 0x6140 : 0x6040));
            goto fin;
        }
        break;
    case 'N':
        if ((*arg == '0' || *arg == '1') && !arg[1] && rx_hz) {
            line_hex("audio_2B_antes", bk_read(BK_A, 0x2B), 4);
            const bool ok = bk_audio_plano(*arg == '1');
            if (ok) plano = *arg == '1';
            line("audio", !ok ? "ERROR" : plano ? "plano" : "normal");
            goto fin;
        }
        break;
    case 'P': capture(arg); goto fin;
    case '?': help(); goto fin;
    default: break;
    }
    line("error", "orden desconocida; ? para ayuda");
fin:
    put("LISTO"); nl();
}

int main(void)
{
    hal_init();
    bk_pins();
    bk_off(BK_A);                       /* cuanto antes; el informe lo repite y lo comprueba */
    bk_off(BK_B);
    stack_paint();
    pin_output(P_ANT_RELAY, false, false);
    pin_output(P_AUDIO_SRC, false, false);
    pin_output(P_KEY_LIGHT, true, false);
    pin_analog(P_AUDIO_IN, PULL_NONE);
    pin_analog(P_BATTERY, PULL_NONE);
    pin_analog(P_SIDE_KEYS, PULL_NONE);
    nor_pins();
    keys_pins();
    adc_ok = adc_init();
    nl();
    help();
    report();
    lcd_test();
    line("pantalla", "barras_enviadas");
    put("LISTO"); nl();

    char cmd[16];
    unsigned n = 0;
    bool overflow = false;
    uint32_t t0 = cycles();
    bool light = true;
    for (;;) {
        wdt_feed();
        if (cycles() - t0 > 500000u * cycles_per_us()) {   /* latido en la luz del teclado */
            t0 = cycles();
            light = !light;
            pin_write(P_KEY_LIGHT, light);
        }
        const int c = uart_getc();
        if (c < 0) continue;
        if (c == '\r' || c == '\n') {
            cmd[n] = 0;
            if (overflow) { line("error", "orden demasiado larga"); put("LISTO"); nl(); }
            else if (n) execute(cmd);
            n = 0;
            overflow = false;
        } else if (n < sizeof cmd - 1) cmd[n++] = (char)c;
        else overflow = true;
    }
}
