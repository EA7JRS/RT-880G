/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Prueba de pantalla: ocho barras de color. El controlador no se puede leer (no
 * hay hilo de vuelta), así que quien identifica el panel es la persona.
 * Secuencia de fábrica 1.16 según uv98 display (MIT, Copyright (c) 2026
 * YaziAranea and contributors). */
#include "drivers.h"
#include "hal.h"

static void byte(uint8_t b)
{
    for (int i = 7; i >= 0; i--) {
        pin_write(P_LCD_MOSI, (b >> i) & 1);
        pin_write(P_LCD_SCK, true);
        pin_write(P_LCD_SCK, false);
    }
}

static void cmd(uint8_t c, const uint8_t *d, unsigned n)
{
    pin_write(P_LCD_DC, false);
    pin_write(P_LCD_CS, false);
    byte(c);
    pin_write(P_LCD_DC, true);
    while (n--) byte(*d++);
    pin_write(P_LCD_CS, true);
}

void lcd_test(void)
{
    /* longitud, orden, datos. 0x36 = 0x00: vertical, 240 de ancho por 320 de alto, como la interfaz (lienzo.h), y
     * colores en orden RGB. Con 0xA8 (la secuencia de uv98) las barras salían tumbadas y con el rojo y el azul
     * cambiados (foto de Manuel, 2026-12-29). */
    static const uint8_t init[] = {
        1, 0x36, 0x00,  1, 0x3A, 0x05,  5, 0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33,
        1, 0xB7, 0x35,  1, 0xBB, 0x2B,  1, 0xC0, 0x2C,  1, 0xC2, 0x01,
        1, 0xC3, 0x23,  1, 0xC4, 0x20,  1, 0xC6, 0x0F,  2, 0xD0, 0xA4, 0xA1,
        14, 0xE0, 0xD0, 0x00, 0x05, 0x0E, 0x15, 0x0D, 0x37, 0x43, 0x47, 0x09, 0x15, 0x12, 0x16, 0x19,
        14, 0xE1, 0xD0, 0x00, 0x05, 0x0D, 0x0C, 0x06, 0x2D, 0x44, 0x40, 0x0E, 0x1C, 0x18, 0x16, 0x19,
        4, 0x2A, 0x00, 0x00, 0x00, 0xEF,  4, 0x2B, 0x00, 0x00, 0x01, 0x3F,
    };
    static const uint16_t color[8] = {  /* blanco, amarillo, cian, verde, magenta, rojo, azul, negro */
        0xFFFF, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0xF800, 0x001F, 0x0000,
    };
    pin_output(P_LCD_BL, false, false);
    pin_output(P_LCD_CS, true, false);
    pin_output(P_LCD_SCK, false, false);
    pin_output(P_LCD_MOSI, false, false);
    pin_output(P_LCD_DC, true, false);
    pin_output(P_LCD_RST, true, false);
    delay_ms(2);
    pin_write(P_LCD_RST, false); delay_ms(2);
    pin_write(P_LCD_RST, true);  delay_ms(120);
    cmd(0x11, 0, 0); delay_ms(120);
    for (unsigned i = 0; i < sizeof init; i += 2u + init[i]) cmd(init[i + 1], &init[i + 2], init[i]);

    cmd(0x2C, 0, 0);
    pin_write(P_LCD_CS, false);
    for (unsigned y = 0; y < 320; y++) {
        wdt_feed();
        for (unsigned x = 0; x < 240; x++) {
            const uint16_t c = (y < 30 && x < 30) ? 0xF800 : color[x / 30]; /* cuadro rojo = esquina 0,0 */
            byte((uint8_t)(c >> 8)); byte((uint8_t)c);
        }
    }
    pin_write(P_LCD_CS, true);
    cmd(0x29, 0, 0);
    pin_write(P_LCD_BL, true);
}
