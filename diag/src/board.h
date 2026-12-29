/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Mapa de pines de la RT-880G. Origen y confianza: docs/drivers/01-mcu-at32f423.md */
#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>

typedef uint8_t pin_t;
enum { PORT_A = 0, PORT_B = 1, PORT_C = 2, PORT_D = 3, PORT_F = 5 };
#define PIN(port, n) ((pin_t)(((port) << 4) | (n)))
#define PIN_PORT(p) ((unsigned)(p) >> 4)
#define PIN_NUM(p)  ((unsigned)(p) & 15u)

#define P_CMX_TXD   PIN(PORT_A, 0)
#define P_CMX_CLK   PIN(PORT_A, 1)
#define P_CMX_RXD   PIN(PORT_A, 2)
#define P_GPS_RX    PIN(PORT_A, 3)
#define P_LCD_BL    PIN(PORT_A, 4)
#define P_AUDIO_IN  PIN(PORT_A, 5)
#define P_BATTERY   PIN(PORT_A, 7)
#define P_BKA_CS    PIN(PORT_A, 8)
#define P_KEY_LIGHT PIN(PORT_A, 9)
#define P_UART_TX   PIN(PORT_A, 11)
#define P_LED_VERDE PIN(PORT_A, 13) /* compartidos con SWDIO / SWCLK (ficha 01) */
#define P_LED_ROJO  PIN(PORT_A, 14)
#define P_UART_RX   PIN(PORT_A, 12)
#define P_LCD_CS    PIN(PORT_A, 15)
#define P_COL3      PIN(PORT_B, 0)
#define P_COL2      PIN(PORT_B, 1)
#define P_COL1      PIN(PORT_B, 2)
#define P_LCD_SCK   PIN(PORT_B, 3)
#define P_MODEM_SEL PIN(PORT_B, 4)
#define P_LCD_MOSI  PIN(PORT_B, 5)
#define P_PTT       PIN(PORT_B, 6)
#define P_MODEM_TX  PIN(PORT_B, 7)  /* bajo = audio del módem hacia TX */
#define P_GPS_EN    PIN(PORT_B, 9)
#define P_COL0      PIN(PORT_B, 10)
#define P_TX_2950   PIN(PORT_B, 11)
#define P_NOR_CS    PIN(PORT_B, 12)
#define P_NOR_SCK   PIN(PORT_B, 13)
#define P_NOR_DO    PIN(PORT_B, 14)
#define P_NOR_DI    PIN(PORT_B, 15)
#define P_SI_SCL    PIN(PORT_C, 0)
#define P_SI_SDA    PIN(PORT_C, 1)
#define P_SIDE_KEYS PIN(PORT_C, 2)
#define P_MIC_SEL   PIN(PORT_C, 3)
#define P_AUDIO_SRC PIN(PORT_C, 4)  /* bajo = BK4819 */
#define P_SI_PWR    PIN(PORT_C, 5)
#define P_BKB_SDA   PIN(PORT_C, 6)
#define P_BKB_CS    PIN(PORT_C, 7)
#define P_BKB_SCK   PIN(PORT_C, 8)
#define P_BKA_SDA   PIN(PORT_C, 9)
#define P_ROW0      PIN(PORT_C, 10)
#define P_ROW1      PIN(PORT_C, 11)
#define P_ROW2      PIN(PORT_C, 12)
#define P_LCD_DC    PIN(PORT_C, 13)
#define P_LCD_RST   PIN(PORT_C, 14)
#define P_HF_TX_PWR PIN(PORT_C, 15)
#define P_ROW3      PIN(PORT_D, 2)
#define P_ANT_RELAY PIN(PORT_F, 0)
#define P_CMX_CS    PIN(PORT_F, 1)
#define P_BKA_SCK   PIN(PORT_F, 6)
#define P_SPK_EN    PIN(PORT_F, 8)  /* bajo = amplificador callado */

#define ADC_AUDIO   5u
#define ADC_BATTERY 7u
#define ADC_SIDE    12u
#endif
