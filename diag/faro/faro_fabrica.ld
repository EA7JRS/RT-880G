/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El faro detrás de la 1.16 de fábrica: en 0x0802F000, donde ella ya es relleno. */
ENTRY(entrada)
MEMORY { FLASH (rx) : ORIGIN = 0x0802F000, LENGTH = 4K }
SECTIONS { .text : { KEEP(*(.entrada)) *(.text*) *(.rodata*) } > FLASH  /DISCARD/ : { *(.data*) *(.bss*) } }
