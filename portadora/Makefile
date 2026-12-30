# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Portadora de calibración del cristal (docs/CALIBRACION-CRISTAL.md): los controladores del diagnóstico con su propio
# main y su propia política (src/policy.c), que deja emitir solo una portadora con el amplificador apagado
CROSS  ?= arm-none-eabi-
B      ?= build
VER    ?= $(shell cat ../VERSION 2>/dev/null || echo 0.0.0)-dev+$(shell git describe --always --dirty 2>/dev/null || echo local)
D      := ../diag/src
DIAG   := startup hal_at32 util bk4819 libc_min
OBJ    := $(DIAG:%=$(B)/d_%.o) $(B)/main.o $(B)/policy.o
WARN   := -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion -Wundef -Wstrict-prototypes
CFLAGS := -std=gnu11 -Os -g -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin \
          -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns -I$(D) $(WARN)

all: $(B)/rt880g-portadora.bin

$(B)/d_%.o: $(D)/%.c $(wildcard $(D)/*.h) Makefile | $(B)
	$(CROSS)gcc $(CFLAGS) -c $< -o $@
$(B)/%.o: src/%.c $(wildcard $(D)/*.h) Makefile | $(B)
	$(CROSS)gcc $(CFLAGS) $(if $(filter main,$*),-DPORT_VERSION='"$(VER)"') -c $< -o $@
$(B)/portadora.elf: $(OBJ) ../diag/diag.ld
	$(CROSS)gcc -mcpu=cortex-m4 -mthumb -nostdlib -Wl,--gc-sections,--fatal-warnings -T ../diag/diag.ld -Wl,-Map=$(B)/portadora.map $(OBJ) -lgcc -o $@
	$(CROSS)size $@
$(B)/rt880g-portadora.bin: $(B)/portadora.elf
	$(CROSS)objcopy -O binary --gap-fill 0xFF --pad-to 0x08040000 $< $@
	python3 ../tools/verify_release.py $@

test: all
	python3 test/emu_portadora.py $(B)/rt880g-portadora.bin

$(B):
	mkdir -p $@
clean:
	rm -rf $(B)
.PHONY: all test clean
