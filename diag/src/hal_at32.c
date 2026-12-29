/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "hal.h"
#include "policy.h"
#include "regs.h"

extern uint32_t _ebss, _estack;
#define STACK_MARK 0x880DA7A5u

static uint32_t cyc_us = 8;

/* ---- pines ---- */
void pin_write(pin_t pin, bool high)
{
    if (!policy_pin(pin, high)) { policy_blocked++; return; }
    if (high) GPIO_SCR(PIN_PORT(pin)) = 1u << PIN_NUM(pin);
    else      GPIO_CLR(PIN_PORT(pin)) = 1u << PIN_NUM(pin);
}

bool pin_read(pin_t pin) { return (GPIO_IDT(PIN_PORT(pin)) >> PIN_NUM(pin)) & 1u; }

static void field2(volatile uint32_t *reg, unsigned n, uint32_t v)
{
    *reg = (*reg & ~(3u << (2u * n))) | (v << (2u * n));
}

void pin_output(pin_t pin, bool initial, bool open_drain)
{
    const unsigned p = PIN_PORT(pin), n = PIN_NUM(pin);
    if (!policy_pin(pin, initial)) { policy_blocked++; return; }
    pin_write(pin, initial);                    /* el nivel, antes que la salida */
    if (open_drain) GPIO_OMODE(p) |= 1u << n; else GPIO_OMODE(p) &= ~(1u << n);
    field2(&GPIO_PULL(p), n, open_drain ? PULL_UP : PULL_NONE);
    field2(&GPIO_CFGR(p), n, 1);
}

void pin_input(pin_t pin, enum pull pull)
{
    field2(&GPIO_PULL(PIN_PORT(pin)), PIN_NUM(pin), pull);
    field2(&GPIO_CFGR(PIN_PORT(pin)), PIN_NUM(pin), 0);
}

void pin_analog(pin_t pin, enum pull pull)
{
    field2(&GPIO_PULL(PIN_PORT(pin)), PIN_NUM(pin), pull);
    field2(&GPIO_CFGR(PIN_PORT(pin)), PIN_NUM(pin), 3);
}

void pin_af(pin_t pin, unsigned af, enum pull pull)
{
    const unsigned p = PIN_PORT(pin), n = PIN_NUM(pin);
    volatile uint32_t *mux = n < 8 ? &GPIO_MUXL(p) : &GPIO_MUXH(p);
    const unsigned s = 4u * (n & 7u);
    *mux = (*mux & ~(15u << s)) | (af << s);
    GPIO_OMODE(p) &= ~(1u << n);
    field2(&GPIO_PULL(p), n, pull);
    field2(&GPIO_CFGR(p), n, 2);
}

/* ---- tiempo y watchdog ---- */
uint32_t cycles(void) { return DWT_CYCCNT; }
uint32_t cycles_per_us(void) { return cyc_us; }
void wdt_feed(void) { WDT_CMD = 0xAAAAu; }

void delay_us(uint32_t us)
{
    const uint32_t t0 = DWT_CYCCNT;
    while (DWT_CYCCNT - t0 < us * cyc_us) { }
}

void delay_ms(uint32_t ms) { while (ms--) { wdt_feed(); delay_us(1000); } }

/* ---- puertos serie ---- */
static void usart_setup(uint32_t base, uint32_t baud, bool tx)
{
    USART_CTRL1(base) = 0;
    USART_CTRL2(base) = 0;
    USART_CTRL3(base) = 0;
    USART_BAUDR(base) = (cyc_us * 1000000u + baud / 2u) / baud;
    USART_CTRL1(base) = (1u << 13) | (1u << 2) | (tx ? 1u << 3 : 0u);
}

void uart_putc(char c)
{
    for (uint32_t i = 0; i < 100000u; i++)
        if (USART_STS(USART6_BASE) & 0x80u) { USART_DT(USART6_BASE) = (uint8_t)c; return; }
}

static int usart_getc(uint32_t base, uint32_t *errors)
{
    const uint32_t sts = USART_STS(base);
    if (!(sts & 0x2Fu)) return -1;
    const int c = (int)(USART_DT(base) & 0xFFu);   /* leer DT también borra los errores */
    if (sts & 0x0Fu) { if (errors) (*errors)++; }
    return (sts & 0x20u) && !(sts & 0x07u) ? c : -1;
}

int uart_getc(void) { return usart_getc(USART6_BASE, NULL); }

bool gps_open(uint32_t baud)
{
    pin_output(P_GPS_EN, true, false);
    pin_af(P_GPS_RX, 7, PULL_UP);
    CRM_APB1EN |= 1u << 17;
    (void)CRM_APB1EN;
    usart_setup(USART2_BASE, baud, false);
    return true;
}

int gps_getc(uint32_t *line_errors) { return usart_getc(USART2_BASE, line_errors); }

void gps_close(void)
{
    USART_CTRL1(USART2_BASE) = 0;
    pin_input(P_GPS_RX, PULL_NONE);
    pin_write(P_GPS_EN, false);
}

/* ---- ADC ---- */
static bool wait_reg(volatile uint32_t *reg, uint32_t mask, uint32_t want)
{
    const uint32_t t0 = DWT_CYCCNT;
    do { if ((*reg & mask) == want) return true; } while (DWT_CYCCNT - t0 < 5000u * cyc_us);
    return false;
}

bool adc_init(void)
{
    CRM_APB2EN |= 1u << 8;
    (void)CRM_APB2EN;
    CRM_MISC1 &= ~(1u << 15);                    /* reloj del ADC desde HCLK */
    ADCCOM_CCTRL &= ~((15u << 16) | (1u << 23)); /* HCLK / 2 = 4 MHz */
    ADC1_CTRL2 = 0;
    ADC1_CTRL1 = 0;
    ADC1_SPT1 = 7u << 6;                         /* canal 12: 640,5 ciclos */
    ADC1_SPT2 = (7u << 21) | (4u << 15);         /* canal 7: 640,5; canal 5: 92,5 */
    ADC1_OSQ1 = 0;
    ADC1_OSQ3 = ADC_BATTERY;
    ADC1_MISC = 9;
    ADC1_CTRL2 = 1;
    if (!wait_reg(&ADC1_STS, 1u << 6, 1u << 6)) return false;
    ADC1_CTRL2 = 1u | (1u << 3);
    if (!wait_reg(&ADC1_CTRL2, 1u << 3, 0)) return false;
    ADC1_CTRL2 = 1u | (1u << 2);
    return wait_reg(&ADC1_CTRL2, 1u << 2, 0);
}

int adc_read(unsigned channel)
{
    int v = -1;
    ADC1_OSQ3 = channel;
    for (int i = 0; i < 2; i++) {                /* la primera, tras cambiar de canal, se tira */
        ADC1_STS = ~0x3Fu;
        ADC1_CTRL2 = 1u | (1u << 30);
        if (!wait_reg(&ADC1_STS, 2u, 2u)) return -1;
        v = (int)(ADC1_ODT & 0xFFFu);
    }
    return v;
}

bool adc_capture(unsigned channel, uint16_t *buf, size_t n, uint32_t *late_max)
{
    const uint32_t period = 125u * cyc_us;       /* 8000 muestras/s */
    if (adc_read(channel) < 0) return false;
    *late_max = 0;
    uint32_t next = DWT_CYCCNT + period;
    for (size_t i = 0; i < n; i++, next += period) {
        while ((int32_t)(DWT_CYCCNT - next) < 0) { }
        const uint32_t late = DWT_CYCCNT - next;
        if (late > *late_max) *late_max = late;
        ADC1_STS = ~0x3Fu;
        ADC1_CTRL2 = 1u | (1u << 30);
        if (!wait_reg(&ADC1_STS, 2u, 2u)) return false;
        buf[i] = (uint16_t)(ADC1_ODT & 0xFFFu);
    }
    return true;
}

/* ---- inicio ---- */
unsigned stack_free(void)
{
    const uint32_t *p = &_ebss;
    while (p < &_estack && *p == STACK_MARK) p++;
    return (unsigned)((const char *)p - (const char *)&_ebss);
}

void stack_paint(void)                           /* tarda unos ms: después de apagar la RF */
{
    uint32_t *here = (uint32_t *)__builtin_frame_address(0) - 16;
    for (uint32_t *p = &_ebss; p < here; p++) *p = STACK_MARK;
}

void hal_init(void)
{
    cyc_us = boot_info.clock_ok ? 8u : 48u;

    DEMCR |= 1u << 24;
    DWT_CTRL |= 1u;

    WDT_CMD = 0xCCCCu;                           /* unos 6,5 s; de 5,8 a 10 por el oscilador */
    WDT_CMD = 0x5555u;
    WDT_DIV = 4;
    WDT_RLD = 4095;
    wdt_feed();

    CRM_APB2EN |= 1u << 5;
    (void)CRM_APB2EN;
    usart_setup(USART6_BASE, 115200, true);
    pin_af(P_UART_TX, 8, PULL_UP);
    pin_af(P_UART_RX, 8, PULL_UP);
}

/* La emisora (radio/) sube el reloj con el PLL después de hal_init(): los retardos y el puerto serie se rehacen con él.
 * El diagnóstico no lo usa y sigue a 8 MHz. */
void hal_clock_mhz(uint32_t mhz)
{
    cyc_us = mhz;
    usart_setup(USART6_BASE, 115200, true);
}
