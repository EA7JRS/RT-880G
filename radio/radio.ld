/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El de diag/, con una zona que se turnan los que nunca van a la vez: el decodificador de APRS por el audio (afsk12.c), el
 * de la identificación de VOR (vorid.c), el medidor de SINAD de DIAG (sinad.c), SCOPE (barrido.c) y los decodificadores de
 * DSC y de SAME. main.c la pone a cero al pasar de uno a otro (docs/ESTUDIO-MEMORIA.md). */
ENTRY(Reset_Handler)
MEMORY {
  FLASH (rx)  : ORIGIN = 0x08002800, LENGTH = 246K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 48K
}
/* La pila arranca 8 bytes por debajo del final: el cargador de Radtel no salta a una aplicación con la pila en
 * 0x2000C000 (probado en la radio el 2026-12-29 con diag/faro; docs/DIAGNOSTICO.md). */
_estack = ORIGIN(RAM) + LENGTH(RAM) - 8;
PROVIDE(PILA_MIN = 4K);
SECTIONS {
  .vectors : { KEEP(*(.vectors)) } > FLASH
  .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
  .ARM.exidx : { *(.ARM.exidx*) } > FLASH
  _sidata = LOADADDR(.data);
  .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
  .noinit (NOLOAD) : { . = ALIGN(4); *(.noinit*) . = ALIGN(4); } > RAM
  __start_turno = ALIGN(4);
  OVERLAY ALIGN(4) : NOCROSSREFS {
    .turno_aprs { *afsk12.o(.bss.dec .bss.cola .bss.enc* .bss.fec_mem .bss.fec_rx .bss.mez .bss.ent .bss.tr) }
    .turno_vor { *vorid.o(.bss.s .bss.plano) }
    .turno_sinad { *sinad.o(.bss.m) *main.o(.bss.sinad_paso) }
    .turno_scope { *barrido.o(.bss.barrido_mem) }
    .turno_dsc { *dsc.o(.bss.d) }
    .turno_same { *same.o(.bss.copy .bss.out_hdr .bss.last_emit) }
  } > RAM
  . = ALIGN(4); __stop_turno = .;
  .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
  ASSERT(_estack - _ebss >= PILA_MIN, "menos pila de la pedida (PILA_MIN: 8 KB; la emisora, 4)")
}
