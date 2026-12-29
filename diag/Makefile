# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
CROSS  ?= arm-none-eabi-
B      ?= build
# Versión: la de ../VERSION; fuera de una release, con el commit detrás (0.0.1-dev+abc1234). La release pasa VER=0.0.1.
VER    ?= $(shell cat ../VERSION 2>/dev/null || echo 0.0.0)-dev+$(shell git describe --always --dirty 2>/dev/null || echo local)
SRC    := startup hal_at32 main policy util bk4819 cmx868 si4732 nor keys lcd libc_min
OBJ    := $(SRC:%=$(B)/%.o)
WARN   := -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion -Wundef -Wstrict-prototypes
CFLAGS := -std=gnu11 -Os -g -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin \
          -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns \
          -fstack-usage -ffile-prefix-map=$(CURDIR)=. $(WARN)

all: $(B)/rt880g-diag.bin $(B)/rt880g-faro.bin $(B)/rt880g-faro-pila.bin $(B)/faro-fabrica.bin

# Faro: solo hace parpadear las luces del teclado y de la pantalla (faro/faro.c), para saber si arranca algo nuestro
$(B)/faro.elf: faro/faro.c faro/faro.ld Makefile | $(B)
	$(CROSS)gcc -std=gnu11 -Os -mcpu=cortex-m4 -mthumb -ffreestanding -nostdlib $(WARN) -T faro/faro.ld $< -o $@
$(B)/rt880g-faro.bin: $(B)/faro.elf
	$(CROSS)objcopy -O binary --gap-fill 0xFF --pad-to 0x08040000 $< $@
# El mismo faro con la pila de fábrica (0x200099C8): si este parpadea y el otro no, el cargador no acepta 0x2000C000
$(B)/faro-pila.elf: faro/faro.c faro/faro.ld Makefile | $(B)
	$(CROSS)gcc -std=gnu11 -Os -mcpu=cortex-m4 -mthumb -ffreestanding -nostdlib $(WARN) -DFARO_PILA=0x200099C8 -T faro/faro.ld $< -o $@
$(B)/rt880g-faro-pila.bin: $(B)/faro-pila.elf
	$(CROSS)objcopy -O binary --gap-fill 0xFF --pad-to 0x08040000 $< $@
$(B)/faro-fabrica.elf: faro/faro.c faro/faro_fabrica.ld Makefile | $(B)
	$(CROSS)gcc -std=gnu11 -Os -mcpu=cortex-m4 -mthumb -ffreestanding -nostdlib $(WARN) -DFARO_FABRICA -T faro/faro_fabrica.ld $< -o $@
$(B)/faro-fabrica.bin: $(B)/faro-fabrica.elf
	$(CROSS)objcopy -O binary $< $@

$(B)/%.o: src/%.c $(wildcard src/*.h) Makefile | $(B)
	$(CROSS)gcc $(CFLAGS) $(if $(filter main,$*),-DDIAG_VERSION='"$(VER)"') -c $< -o $@

$(B)/diag.elf: $(OBJ) diag.ld
	$(CROSS)gcc -mcpu=cortex-m4 -mthumb -nostdlib -Wl,--gc-sections,--fatal-warnings -T diag.ld -Wl,-Map=$(B)/diag.map $(OBJ) -lgcc -o $@
	$(CROSS)size $@

# Imagen completa, 246 bloques, rellena con FF: es lo que espera el cargador de Radtel
$(B)/rt880g-diag.bin: $(B)/diag.elf
	$(CROSS)objcopy -O binary --gap-fill 0xFF --pad-to 0x08040000 $< $@

$(B)/test_host: test/test_host.c src/util.c src/policy.c $(wildcard src/*.h) | $(B)
	$(CC) -std=gnu11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all $(WARN) -Isrc $(filter %.c,$^) -lm -o $@

test: $(B)/test_host all
	$(B)/test_host
	python3 test/emu.py $(B)/rt880g-diag.bin
	python3 ../tools/rt880_diag.py --autoprueba

$(B):
	mkdir -p $@
clean:
	rm -rf $(B)
.PHONY: all test clean
