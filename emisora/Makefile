# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Emisora: lógica y pantallas, sin nada de la placa.
#   make test      pruebas en el PC, con vigilancia de memoria
#   make capturas  dibuja cada pantalla en docs/img (necesita Pillow)
#   make tamano    lo que ocupa en el Cortex-M4
O := build
W := ../core/wavexplus/src
NUESTRO := src/bandas.c src/vfo.c src/smeter.c src/baliza.c src/trama.c src/estaciones.c src/mensajes.c src/aprs.c src/editor.c src/teclas.c src/ajustes.c src/funciones.c src/altura.c src/rastro.c src/guarda.c src/nor.c src/satelites.c gui/lienzo.c gui/pantalla.c gui/pantalla_aprs.c gui/pantalla_menu.c gui/pantalla_mapa.c gui/mando.c gui/memoria.c gui/fuentes.c gui/simbolos.c
NUCLEO := $(W)/gps.c $(W)/geo.c $(W)/fmath.c $(W)/ax25.c $(W)/fx25.c $(W)/il2p.c $(W)/aprs_fmt.c $(W)/sats.c $(W)/sgp4.c
# en la radio y en el navegador no hay biblioteca de C
LIBRE := $(W)/mini.c ../core/port/src/cadenas.c
INC := -Isrc -Igui -I$(W) -I../core/port/src
AVISOS := -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion -Wstrict-prototypes
SAN := -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all

$(O)/nucleo_%.o: $(W)/%.c | $(O)
	$(CC) $(SAN) $(FIRMA) -w $(INC) -c $< -o $@
$(O)/test: test/test_emisora.c $(NUESTRO) $(NUCLEO:$(W)/%.c=$(O)/nucleo_%.o)
	$(CC) -std=gnu11 $(SAN) $(FIRMA) $(AVISOS) $(INC) $^ -lm -o $@
$(O)/captura: sim/captura.c $(NUESTRO) $(NUCLEO:$(W)/%.c=$(O)/nucleo_%.o)
	$(CC) -std=gnu11 $(SAN) $(AVISOS) $(INC) $^ -lm -o $@
$(O)/test_nor: test/test_nor.c src/nor.c src/guarda.c
	$(CC) -std=gnu11 $(SAN) $(AVISOS) $(INC) $^ -o $@
test: $(O)/test $(O)/test_nor
	./$(O)/test
	./$(O)/test_nor
capturas: $(O)/captura
	mkdir -p $(O)/ppm && ./$(O)/captura $(O)/ppm && python3 sim/a_png.py $(O)/ppm ../docs/img
# Contra el SmartBeaconing y el SLOT de Dire Wolf: make direwolf DW=<clon de wb2osz/direwolf>
direwolf: $(O)/test
	{ sed -n '/^static float heading_change/,/^}/p' $(DW)/src/beacon.c; awk '/^static time_t sb_calculate_next_time/{n++} n==2{print} n==2&&/^}/{exit}' $(DW)/src/beacon.c; } > $(O)/dw.inc
	$(CC) -std=gnu11 $(SAN) $(INC) -I$(O) -w test/contra_direwolf.c src/baliza.c src/trama.c $(NUCLEO:$(W)/%.c=$(O)/nucleo_%.o) -lm -o $(O)/dw
	./$(O)/dw
tamano: | $(O)
	for f in $(NUESTRO) $(NUCLEO) $(LIBRE); do arm-none-eabi-gcc -std=gnu11 -mcpu=cortex-m4 -mthumb -Os -ffreestanding -fno-builtin -isystem ../core/port/libre $(INC) -w -Werror=implicit-function-declaration -c $$f -o $(O)/m4_$$(basename $$f .c).o || exit 1; done
	arm-none-eabi-size -t $(O)/m4_*.o
$(O):
	mkdir -p $@
clean:
	rm -rf $(O)
.PHONY: test capturas tamano direwolf clean
# La emisora en el navegador (necesita clang y wasm-ld): build/radio.html
web: | $(O)
	clang --target=wasm32 -std=gnu11 -Os -ffreestanding -nostdlib -fno-builtin -isystem ../core/port/libre $(INC) -w sim/web.c $(NUESTRO) $(NUCLEO) $(LIBRE) -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o $(O)/radio.wasm
	python3 sim/a_html.py sim/radio.html $(O)/radio.wasm $(O)/radio.html
.PHONY: web
