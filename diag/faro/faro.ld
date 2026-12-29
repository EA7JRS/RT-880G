/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
ENTRY(arranque)
MEMORY { FLASH (rx) : ORIGIN = 0x08002800, LENGTH = 246K }
SECTIONS { .vectors : { KEEP(*(.vectors)) } > FLASH  .text : { *(.text*) *(.rodata*) } > FLASH  /DISCARD/ : { *(.data*) *(.bss*) } }
