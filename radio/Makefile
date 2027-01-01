# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# La emisora en la RT-880G: emisora/ (lógica y pantallas) + los drivers de diag/ + radio/src (la placa).
# Primera versión: solo recepción y flash solo lectura. make → build/rt880g-radio.bin
CROSS ?= arm-none-eabi-
B     ?= build
VER   ?= $(shell cat ../VERSION 2>/dev/null || echo 0.0.0)-dev+$(shell git describe --always --dirty 2>/dev/null || echo local)
E     := ../emisora
W     := ../core/wavexplus/src
# lo que la emisora lleva, como en emisora/Makefile (tamano)
NUESTRO := $(shell sed -n 's/^NUESTRO := //p' $(E)/Makefile)
NUCLEO  := $(shell sed -n 's/^NUCLEO := //p' $(E)/Makefile | sed 's|\$$(W)|$(W)|g; s|\.\./core|../core|g')
# dschf.c no: aún no tiene audio en esta radio (src/sin_audio.c). vorid.c comparte la RAM con el de APRS (radio.ld)
LOGICA  := $(addprefix $(E)/,$(NUESTRO)) $(filter-out %/dschf.c,$(NUCLEO)) $(W)/mini.c $(W)/sinad.c ../core/port/src/cadenas.c
DIAG    := startup hal_at32 policy util bk4819 keys
PLACA   := main placa reloj si_fm hora_rds silen lineal oidas kiss cable mdc audio sin_audio
CPU   := -mcpu=cortex-m4 -mthumb -mfloat-abi=soft
COMUN := -std=gnu11 -Os -g -MMD -MP $(CPU) -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns
ILOG  := -I$(E)/src -I$(E)/gui -I../core/src -I$(W) -I../core/port/src -isystem ../core/port/libre
INC   := -Isrc -I../diag/src -I$(E)/src -I$(E)/gui -I../core/src -I$(W) -I../core/port/src -isystem ../core/port/libre
WARN  := -Wall -Wextra -Werror -Wshadow -Wno-sign-conversion -Wstrict-prototypes
O_LOG := $(patsubst %.c,$(B)/log/%.o,$(notdir $(LOGICA)))
O_DIAG:= $(DIAG:%=$(B)/diag/%.o)
O_PL  := $(PLACA:%=$(B)/%.o)
vpath %.c $(sort $(dir $(LOGICA)))

# Pila: 6 KB como mínimo (el diagnóstico, 8). Medido en la emulación: como mucho 1,3 KB, con el APRS de PA5 en marcha
all: $(B)/rt880g-radio.bin

# Con -MMD cada objeto se rehace si cambia una cabecera que usa: al cambiar de rama, un mando.o viejo con otro
# ajustes_t dejaba la emisora rota (2026-12-30)
-include $(O_PL:.o=.d) $(O_DIAG:.o=.d) $(O_LOG:.o=.d)

# la versión, en un archivo que solo cambia cuando cambia ella: así se rehace lo que la enseña
$(B)/version: FORCE | $(B)
	@echo '$(VER)' | cmp -s - $@ || echo '$(VER)' > $@
$(B)/main.o $(B)/log/pantalla_menu.o: $(B)/version
FORCE:

$(B)/log/%.o: %.c | $(B)
	$(CROSS)gcc $(COMUN) $(ILOG) $(if $(filter pantalla_menu,$*),-DVERSION_FW='"$(VER)"') -w -Werror=implicit-function-declaration -c $< -o $@
$(B)/diag/%.o: ../diag/src/%.c | $(B)
	$(CROSS)gcc $(COMUN) -I../diag/src $(WARN) -c $< -o $@
$(B)/%.o: src/%.c $(wildcard src/*.h) Makefile | $(B)
	$(CROSS)gcc $(COMUN) $(INC) $(WARN) $(if $(filter main,$*),-DRADIO_VERSION='"$(VER)"') -c $< -o $@

$(B)/radio.elf: $(O_PL) $(O_DIAG) $(O_LOG) radio.ld Makefile
	$(CROSS)gcc $(CPU) -nostdlib -Wl,--gc-sections,--fatal-warnings -T radio.ld -Wl,--defsym=PILA_MIN=4096 -Wl,-Map=$(B)/radio.map $(O_PL) $(O_DIAG) $(O_LOG) -lgcc -o $@
	$(CROSS)size $@

# Imagen completa, 246 bloques, rellena con FF: es lo que espera el cargador de Radtel
$(B)/rt880g-radio.bin: $(B)/radio.elf
	$(CROSS)objcopy -O binary --gap-fill 0xFF --pad-to 0x08040000 $< $@
	python3 ../tools/verify_release.py $@

$(B):
	mkdir -p $@/log $@/diag
clean:
	rm -rf $(B)
.PHONY: all clean test
# el silenciador en el PC (C puro)
test:
	mkdir -p $(B)/log $(B)/diag && gcc -O2 -Wall -Wextra -Werror -o $(B)/test_silen test/test_silen.c src/silen.c && $(B)/test_silen
	gcc -O2 -Wall -Wextra -Werror -I../emisora/src -I../core/src -I$(W) -I../core/port/src -o $(B)/test_lineal test/test_lineal.c src/lineal.c src/silen.c ../emisora/src/sonido.c && $(B)/test_lineal
	gcc -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -I$(W) -I../core/port/src -o $(B)/test_oidas test/test_oidas.c src/oidas.c $(W)/ax25.c $(W)/fx25.c $(W)/il2p.c && $(B)/test_oidas
	gcc -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -o $(B)/test_kiss test/test_kiss.c src/kiss.c && $(B)/test_kiss
	gcc -O2 -Wall -Wextra -Werror -fsanitize=address,undefined -o $(B)/test_mdc test/test_mdc.c src/mdc.c -lm && $(B)/test_mdc
	gcc -O2 -Wall -Wextra -Werror -I../core/wavexplus/src -I../core/port/src -I../core/src -o $(B)/test_hora_rds test/test_hora_rds.c src/hora_rds.c ../core/wavexplus/src/rds.c ../core/wavexplus/src/gps.c ../core/wavexplus/src/fmath.c -lm && $(B)/test_hora_rds
	gcc -O2 -Wall -Wextra -Werror -I../core/src -o $(B)/test_vorid test/test_vorid.c ../core/src/vorid.c -lm && $(B)/test_vorid
	gcc -O2 -Wall -Wextra -Werror -o $(B)/test_afina test/test_afina.c && $(B)/test_afina
	gcc -O2 -Wall -Wextra -Werror -o $(B)/test_reposo test/test_reposo.c && $(B)/test_reposo
	gcc -O2 -Wall -Wextra -Werror -I$(W) -o $(B)/test_paso8k test/test_paso8k.c $(W)/sinad.c -lm && $(B)/test_paso8k
	python3 ../tools/traza.py --autoprueba
	python3 ../tools/barrido.py --autoprueba
	python3 ../tools/aprs_oidas.py --autoprueba
	python3 ../tools/mdc1200.py --autoprueba
