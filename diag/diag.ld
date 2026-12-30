/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
ENTRY(Reset_Handler)
MEMORY {
  FLASH (rx)  : ORIGIN = 0x08002800, LENGTH = 246K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 48K
}
/* La pila arranca 8 bytes por debajo del final: el cargador de Radtel no salta a una aplicación con la pila en
 * 0x2000C000 (probado en la radio el 2026-12-29 con diag/faro; docs/DIAGNOSTICO.md). */
_estack = ORIGIN(RAM) + LENGTH(RAM) - 8;
PROVIDE(PILA_MIN = 8K);         /* la emisora la baja con --defsym (radio/Makefile) */
SECTIONS {
  .vectors : { KEEP(*(.vectors)) } > FLASH
  .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
  .ARM.exidx : { *(.ARM.exidx*) } > FLASH
  _sidata = LOADADDR(.data);
  .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
  .noinit (NOLOAD) : { . = ALIGN(4); *(.noinit*) . = ALIGN(4); } > RAM
  .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
  ASSERT(_estack - _ebss >= PILA_MIN, "menos pila de la pedida (PILA_MIN: 8 KB; la emisora, 6)")
}
