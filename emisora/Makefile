# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Emisora: lógica y pantallas, sin nada de la placa.
#   make test      pruebas en el PC, con vigilancia de memoria
#   make capturas  dibuja cada pantalla en docs/img (necesita Pillow)
#   make tamano    lo que ocupa en el Cortex-M4
O := build
W := ../core/wavexplus/src
NUESTRO := src/bandas.c src/cb27.c src/espurias.c src/vfo.c src/smeter.c src/baliza.c src/trama.c src/estaciones.c src/mensajes.c src/aprs.c src/editor.c src/teclas.c src/ajustes.c src/funciones.c src/altura.c src/rastro.c src/guarda.c src/nor.c src/carga.c src/faros.c src/simb.c src/enlace.c src/satelites.c src/alerta.c src/escucha.c src/pasos.c src/sonido.c src/modem.c src/cw.c gui/lienzo.c gui/pantalla.c gui/pantalla_aprs.c gui/pantalla_menu.c gui/pantalla_mapa.c gui/pantalla_socorro.c gui/pantalla_cielo.c gui/pantalla_fm.c gui/mando.c gui/memoria.c gui/fuentes.c
NUCLEO := $(W)/gps.c $(W)/geo.c $(W)/fmath.c $(W)/ax25.c $(W)/fx25.c $(W)/il2p.c $(W)/aprs_fmt.c $(W)/sats.c $(W)/sgp4.c $(W)/dsc.c $(W)/b406.c $(W)/ibp.c $(W)/same.c $(W)/analog.c $(W)/rds.c $(W)/tonefind.c $(W)/region.c $(W)/bandplan.c $(W)/cwkeyer.c ../core/src/acars.c ../core/src/vor.c ../core/src/vorid.c ../core/src/afsk12.c ../core/src/afsk300.c ../core/src/dschf.c
OBJ_NUCLEO := $(patsubst %.c,$(O)/nucleo_%.o,$(notdir $(NUCLEO)))
# en la radio y en el navegador no hay biblioteca de C
LIBRE := $(W)/mini.c ../core/port/src/cadenas.c
INC := -Isrc -I../core/src -Igui -I$(W) -I../core/port/src
AVISOS := -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion -Wstrict-prototypes
SAN := -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all

$(O)/nucleo_%.o: $(W)/%.c | $(O)
	$(CC) $(SAN) $(FIRMA) -w $(INC) -c $< -o $@
$(O)/nucleo_vor.o $(O)/nucleo_vorid.o $(O)/nucleo_afsk12.o $(O)/nucleo_afsk300.o $(O)/nucleo_dschf.o $(O)/nucleo_acars.o: $(O)/nucleo_%.o: ../core/src/%.c | $(O)
	$(CC) $(SAN) $(FIRMA) $(INC) -c $< -o $@
# El «aire» de las pruebas y del simulador (sim/aire.h) emite el FSK con fsk48.c de WAVE-X+, que la radio ya no lleva:
# así la emisión de la radio se contrasta con un código que no es el suyo
AIRE := $(O)/nucleo_fsk48.o
# El filtro de CW de WAVE-X+ (adsp.c): en las pruebas, para comprobar que cada opción del menú llega al filtro que dice
PRUEBA := $(O)/nucleo_adsp.o
$(O)/test: test/test_emisora.c $(NUESTRO) $(OBJ_NUCLEO) $(AIRE) $(PRUEBA)
	$(CC) -std=gnu11 $(SAN) $(FIRMA) $(AVISOS) $(INC) $^ -lm -o $@
$(O)/captura: sim/captura.c $(NUESTRO) $(OBJ_NUCLEO) $(AIRE)
	$(CC) -std=gnu11 $(SAN) $(AVISOS) $(INC) $^ -lm -o $@
$(O)/test_nor: test/test_nor.c src/nor.c src/guarda.c src/carga.c src/faros.c src/simb.c src/enlace.c src/satelites.c $(O)/nucleo_geo.o $(O)/nucleo_fmath.o $(O)/nucleo_sats.o $(O)/nucleo_sgp4.o
	$(CC) -std=gnu11 $(SAN) $(AVISOS) $(INC) $^ -lm -o $@
# El martillo (test/martillo.c): golpes al azar a toda la emisora. make martillo N=2000000 S=5 para una tanda larga
$(O)/martillo: test/martillo.c $(NUESTRO) ../radio/src/lineal.c ../radio/src/silen.c $(OBJ_NUCLEO)
	$(CC) -std=gnu11 $(SAN) $(INC) -I../radio/src $^ -lm -o $@
N ?= 150000
S ?= 7
martillo: $(O)/martillo
	./$(O)/martillo $(N) $(S)
	./$(O)/martillo $(N) $(S) tx
test: $(O)/test $(O)/test_nor martillo
	./$(O)/test
	./$(O)/test_nor
capturas: $(O)/captura
	mkdir -p $(O)/ppm && ./$(O)/captura $(O)/ppm && python3 sim/a_png.py $(O)/ppm ../docs/img
# Contra el SmartBeaconing y el SLOT de Dire Wolf: make direwolf DW=<clon de wb2osz/direwolf>
direwolf: $(O)/test
	{ sed -n '/^static float heading_change/,/^}/p' $(DW)/src/beacon.c; awk '/^static time_t sb_calculate_next_time/{n++} n==2{print} n==2&&/^}/{exit}' $(DW)/src/beacon.c; } > $(O)/dw.inc
	$(CC) -std=gnu11 $(SAN) $(INC) -I$(O) -w test/contra_direwolf.c src/baliza.c src/trama.c $(OBJ_NUCLEO) -lm -o $(O)/dw
	./$(O)/dw
# Lo que ocupa de verdad: enlazada con --gc-sections, con las funciones de sim/web.c como raíces, menos el simulador,
# más los drivers del diagnóstico (diag/). Falla si no cabe en los 251 904 bytes. LTO=1: con -flto (el simulador, sin)
M4 := -std=gnu11 -mcpu=cortex-m4 -mthumb -Os -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -isystem ../core/port/libre $(INC) -I$(O) -w -Werror=implicit-function-declaration
tamano: | $(O)
	mkdir -p $(O)/m4 && python3 sim/a_h.py datos/vor.dat vor_dat $(O)/vor_dat.h && python3 sim/a_h.py datos/simbolos.dat simb_dat $(O)/simb_dat.h
	for f in $(NUESTRO) $(NUCLEO); do arm-none-eabi-gcc $(M4) $(if $(LTO),-flto) -c $$f -o $(O)/m4/$$(basename $$f .c).o || exit 1; done
	for f in $(LIBRE) sim/web.c $(W)/fsk48.c; do arm-none-eabi-gcc $(M4) -c $$f -o $(O)/m4/$$(basename $$f .c).o || exit 1; done
	arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -Os $(if $(LTO),-flto) -ffreestanding -fno-builtin -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-e,inicio $$(python3 ../tools/tamano.py --raices sim/web.c) -Wl,-Map,$(O)/m4/emisora.map $(O)/m4/*.o -lgcc -o $(O)/m4/emisora.elf 2>&1 | grep -v lto-wrapper || true
	$(MAKE) -s -C ../diag build/diag.elf >/dev/null
	python3 ../tools/tamano.py $(O)/m4/emisora.elf $(O)/m4/web.o $(O)/m4/fsk48.o ../diag/build/diag.elf
$(O):
	mkdir -p $@
clean:
	rm -rf $(O)
.PHONY: test capturas tamano direwolf clean martillo
# La emisora en el navegador (necesita clang y wasm-ld): build/radio.html
web: | $(O)
	python3 sim/a_h.py datos/vor.dat vor_dat $(O)/vor_dat.h
	python3 sim/a_h.py datos/simbolos.dat simb_dat $(O)/simb_dat.h
	clang --target=wasm32 -std=gnu11 -Os -ffreestanding -nostdlib -fno-builtin -isystem ../core/port/libre $(INC) -I$(O) -w sim/web.c $(NUESTRO) $(NUCLEO) $(W)/fsk48.c $(LIBRE) -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o $(O)/radio.wasm
	python3 sim/a_html.py sim/radio.html $(O)/radio.wasm $(O)/radio.html
.PHONY: web
