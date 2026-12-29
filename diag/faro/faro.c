/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Faro: la prueba más pequeña posible tras el cargador de Radtel. No cambia el reloj, no usa la RAM más que para la pila,
 * no arranca el watchdog ni ningún periférico. Cierra las puertas de transmisión (lo mismo que el diagnóstico, lo primero)
 * y hace parpadear la luz del teclado (PA9) y la de la pantalla (PA4) en contrafase. Si parpadean, la radio arranca
 * nuestro código desde 0x08002800 y el fallo del diagnóstico está después; si no, está antes (el salto o los pines). */
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define GPIO(p, o) REG(0x40020000u + 0x400u * (p) + (o))
#define CFGR 0x00u
#define OMODE 0x04u
#define PULL 0x0Cu
#define SCR 0x18u
#define CLR 0x28u
#define CRM_AHBEN1 REG(0x40023830u)
#define WDT_CMD REG(0x40003000u)
enum { A = 0, B = 1, C = 2, F = 5 };

static inline __attribute__((always_inline)) void out(unsigned p, unsigned n, int high)
{
    if (high) GPIO(p, SCR) = 1u << n; else GPIO(p, CLR) = 1u << n;
    GPIO(p, OMODE) &= ~(1u << n);
    GPIO(p, PULL) &= ~(3u << (2u * n));
    GPIO(p, CFGR) = (GPIO(p, CFGR) & ~(3u << (2u * n))) | (1u << (2u * n));
}

__attribute__((noreturn, used)) void faro(void)
{
    CRM_AHBEN1 |= 0x2Fu;                 /* GPIO A, B, C, D y F */
    (void)CRM_AHBEN1;
    out(C, 15, 0);                       /* las mismas puertas cerradas que el diagnóstico */
    out(B, 11, 0);
    out(B, 7, 1);
    out(C, 3, 0);
    out(F, 8, 0);
    out(A, 9, 1);                        /* luz del teclado */
    out(A, 4, 0);                        /* luz de la pantalla */
    for (unsigned k = 0;; k++) {
        WDT_CMD = 0xAAAAu;               /* por si el cargador dejó el watchdog en marcha; si no, no hace nada */
        for (volatile uint32_t i = 0; i < 400000u; i++) { }
        if (k & 1) { GPIO(A, SCR) = 1u << 9; GPIO(A, CLR) = 1u << 4; }
        else { GPIO(A, CLR) = 1u << 9; GPIO(A, SCR) = 1u << 4; }
    }
}

#ifdef FARO_FABRICA
/* Para colgar detrás de la 1.16 de fábrica (tools/faro_fabrica.py): su tabla de vectores, su pila; solo se cambia el
 * vector de arranque para que salte aquí. Si así parpadea y el faro solo no, el fallo está en nuestra tabla o la pila. */
__attribute__((section(".entrada"), naked, noreturn, used)) void entrada(void) { __asm volatile("cpsid i\n b faro"); }
#else
/* La pila de arranque: 8 bytes por debajo del final, como el diagnóstico. Con 0x2000C000, el final justo, el cargador
 * de Radtel no salta (probado el 2026-12-29); con la de fábrica, 0x200099C8 (rt880g-faro-pila.bin), sí. */
#ifndef FARO_PILA
#define FARO_PILA 0x2000BFF8
#endif
#define TXT_(x) #x
#define TXT(x) TXT_(x)
__attribute__((naked, noreturn, used)) void arranque(void)
{
    __asm volatile(
        "cpsid i            \n"
        "ldr   r0, =" TXT(FARO_PILA) " \n"
        "msr   msp, r0      \n"
        "ldr   r1, =0xE000ED08 \n"
        "ldr   r0, =0x08002800 \n"
        "str   r0, [r1]     \n"
        "dsb                \n"
        "isb                \n"
        "b     faro         \n");
}

__attribute__((naked, noreturn, used)) void parado(void) { __asm volatile("b ."); }

__attribute__((section(".vectors"), used)) const void *const vectores[16] = {
    (void *)FARO_PILA, (void *)arranque, (void *)parado, (void *)parado, (void *)parado, (void *)parado, (void *)parado,
    0, 0, 0, 0, (void *)parado, (void *)parado, 0, (void *)parado, (void *)parado,
};
#endif
