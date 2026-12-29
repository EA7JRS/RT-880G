/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef HAL_H
#define HAL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "board.h"

enum pull { PULL_NONE = 0, PULL_UP = 1, PULL_DOWN = 2 };

struct boot_info {              /* estado heredado, tomado antes de cambiar nada */
    uint32_t crm_ctrl, crm_cfg, crm_misc1, crm_bpdc, crm_ctrlsts, crm_piclks;
    uint32_t clock_ok;
};
extern struct boot_info boot_info;

void pin_write(pin_t pin, bool high);
bool pin_read(pin_t pin);
void pin_output(pin_t pin, bool initial, bool open_drain);
void pin_input(pin_t pin, enum pull pull);
void pin_analog(pin_t pin, enum pull pull);
void pin_af(pin_t pin, unsigned af, enum pull pull);

void hal_init(void);
void hal_clock_mhz(uint32_t mhz);  /* tras cambiar el reloj del sistema */
void delay_us(uint32_t us);
void delay_ms(uint32_t ms);     /* alimenta el watchdog */
uint32_t cycles(void);
uint32_t cycles_per_us(void);
void wdt_feed(void);

void uart_putc(char c);
int  uart_getc(void);           /* -1 si no hay nada */

bool gps_open(uint32_t baud);
int  gps_getc(uint32_t *line_errors);
void gps_close(void);

bool adc_init(void);
int  adc_read(unsigned channel);            /* -1 si falla */
bool adc_capture(unsigned channel, uint16_t *buf, size_t n, uint32_t *late_max);
void stack_paint(void);
unsigned stack_free(void);
#endif
