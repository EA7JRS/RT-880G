/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Arranque. Lo PRIMERO es dejar las puertas de transmisión cerradas: antes que
 * el reloj, antes que la RAM y sin depender de nada más.
 * La secuencia de paso a HICK de 8 MHz sigue la del SDK de Artery y la de
 * uv98 diag-startup (MIT, Copyright (c) 2026 YaziAranea and contributors). */
#include "hal.h"
#include "policy.h"
#include "regs.h"

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);
struct boot_info boot_info __attribute__((section(".noinit")));

#define ALWAYS static inline __attribute__((always_inline))

ALWAYS void early_out(unsigned port, unsigned n, bool high)
{
    if (high) GPIO_SCR(port) = 1u << n; else GPIO_CLR(port) = 1u << n;
    GPIO_OMODE(port) &= ~(1u << n);
    GPIO_PULL(port)  &= ~(3u << (2u * n));
    GPIO_CFGR(port)   = (GPIO_CFGR(port) & ~(3u << (2u * n))) | (1u << (2u * n));
}

ALWAYS void tx_gates_off(void)
{
    CRM_AHBEN1 |= 0x2Fu;                 /* GPIO A, B, C, D y F */
    (void)CRM_AHBEN1;
    early_out(PORT_C, 15, false);        /* sin alimentación de TX en HF */
    early_out(PORT_B, 11, false);        /* selector 29/50 en reposo */
    early_out(PORT_B, 7, true);          /* módem separado del transmisor */
    early_out(PORT_C, 3, false);         /* micrófono fuera */
    early_out(PORT_F, 8, false);         /* altavoz callado */
}

ALWAYS bool wait_bits(volatile uint32_t *reg, uint32_t mask, uint32_t want)
{
    for (uint32_t i = 0; i < 200000u; i++)
        if ((*reg & mask) == want) return true;
    return false;
}

ALWAYS bool clock_hick8(void)
{
    CRM_MISC2 |= 0x30u;                                  /* cambio gradual */
    CRM_CTRL |= 1u;
    if (!wait_bits(&CRM_CTRL, 2u, 2u)) return false;
    CRM_MISC2 = (CRM_MISC2 & ~0x70000u) | 0x40000u;      /* HICK / 16 */
    for (volatile int i = 0; i < 40; i++) { }
    CRM_MISC1 &= ~0x4000u;                               /* HICK directo de 8 MHz */
    __asm volatile ("isb" ::: "memory");              /* hoja de erratas ES0010, 1.9.1 */
    CRM_CFG &= ~3u;
    if (!wait_bits(&CRM_CFG, 0xCu, 0u)) return false;
    CRM_CFG &= ~0xFCF0u;                                 /* AHB, APB1 y APB2 sin dividir */
    CRM_MISC2 &= ~0x70000u;
    for (volatile int i = 0; i < 40; i++) { }
    CRM_MISC2 &= ~0x30u;
    return true;
}

__attribute__((noreturn, used)) void start_c(void)
{
    tx_gates_off();

    SYST_CSR = 0;
    for (unsigned i = 0; i < 8; i++) { NVIC_ICER(i) = ~0u; NVIC_ICPR(i) = ~0u; }

    boot_info.crm_ctrl = CRM_CTRL;
    boot_info.crm_cfg = CRM_CFG;
    boot_info.crm_misc1 = CRM_MISC1;
    boot_info.crm_bpdc = CRM_BPDC;
    boot_info.crm_ctrlsts = CRM_CTRLSTS;
    boot_info.crm_piclks = CRM_PICLKS;

    /* Nada heredado sigue moviendo datos: DMA, temporizadores, SPI, USART, ADC, DAC */
    CRM_AHBRST1 |= 0x01400000u;  CRM_AHBRST1 &= ~0x01400000u;
    CRM_APB1RST |= 0x20EEC1F7u;  CRM_APB1RST &= ~0x20EEC1F7u;
    CRM_APB2RST |= 0x00071131u;  CRM_APB2RST &= ~0x00071131u;

    boot_info.clock_ok = clock_hick8();

    for (uint32_t *s = &_sidata, *d = &_sdata; d < &_edata; ) *d++ = *s++;
    for (uint32_t *d = &_sbss; d < &_ebss; ) *d++ = 0;
    main();
    for (;;) { }
}

__attribute__((naked, noreturn, used)) void Reset_Handler(void)
{
    __asm volatile(
        "cpsid i            \n"
        "movs  r0, #0       \n"
        "msr   control, r0  \n"
        "msr   basepri, r0  \n"
        "isb                \n"
        "ldr   r0, =_estack \n"
        "msr   msp, r0      \n"
        "ldr   r1, =0xE000ED08 \n"
        "ldr   r0, =0x08002800 \n"
        "str   r0, [r1]     \n"
        "dsb                \n"
        "isb                \n"
        "b     start_c      \n");
}

/* Fallo: puertas cerradas, aviso por el cable y a esperar al watchdog. */
__attribute__((noreturn, used)) void fault_c(const uint32_t *frame)
{
    tx_gates_off();
    const uint32_t v[3] = { frame[6], frame[5], SCB_CFSR };
    const char *msg = "\r\nFALLO pc/lr/cfsr=";
    while (*msg) uart_putc(*msg++);
    for (int k = 0; k < 3; k++) {
        for (int s = 28; s >= 0; s -= 4) uart_putc("0123456789ABCDEF"[(v[k] >> s) & 15u]);
        uart_putc(' ');
    }
    uart_putc('\r'); uart_putc('\n');
    for (;;) { }
}

__attribute__((naked, noreturn, used)) void Fault_Handler(void)
{
    __asm volatile("mrs r0, msp \n b fault_c \n");
}

typedef void (*vector_t)(void);
__attribute__((section(".vectors"), used)) static const vector_t vectors[16 + 96] = {
    [0] = (vector_t)&_estack,
    [1] = Reset_Handler,
    [2 ... 6] = Fault_Handler,
    [11] = Fault_Handler, [12] = Fault_Handler,
    [14 ... 111] = Fault_Handler,
};
