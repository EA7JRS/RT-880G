# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# El instalador web. Necesita clang, wasm-ld, node y python3.
#   make test   el cable contra el código de la radio
#   make        build/instalador.html, un solo archivo
O := build
E := ../emisora
W := ../core/wavexplus/src
FUENTES := radio.c $(E)/src/enlace.c $(E)/src/nor.c $(E)/src/guarda.c $(E)/src/carga.c $(E)/src/faros.c $(E)/src/simb.c $(E)/src/satelites.c $(W)/sats.c $(W)/sgp4.c $(W)/geo.c $(W)/fmath.c $(W)/mini.c ../core/port/src/cadenas.c
all: $(O)/instalador.html
$(O)/instalador.html: pagina.html nucleo.js hacer.py $(O)/radio.wasm $(E)/datos/vor.dat $(E)/datos/simbolos.dat ../tools/navaids/aip_es.txt
	python3 hacer.py pagina.html nucleo.js $(O)/radio.wasm $(E)/datos/vor.dat $(E)/datos/simbolos.dat $@
$(O)/radio.wasm: $(FUENTES) $(E)/sim/chip.h | $(O)
	clang --target=wasm32 -std=gnu11 -Os -ffreestanding -nostdlib -fno-builtin -isystem ../core/port/libre -I$(E)/src -I$(W) -I../core/port/src -w $(FUENTES) -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o $@
$(O):
	mkdir -p $@
test: $(O)/radio.wasm
	python3 ../tools/navaids/vor_flash.py prueba/navaids.csv $(O)/prueba_vor.dat 2026-12-28
	rm -f $(O)/prueba_clave $(O)/prueba_clave.pub && ssh-keygen -q -t ed25519 -N "" -C prueba -f $(O)/prueba_clave
	echo "EA7JRS namespaces=\"rt880g\" $$(cat $(O)/prueba_clave.pub)" > $(O)/prueba_firmantes
	printf 'aa  rt880g-radio-0.0.5.bin\n' > $(O)/prueba_sumas && rm -f $(O)/prueba_sumas.sig && ssh-keygen -q -Y sign -f $(O)/prueba_clave -n rt880g $(O)/prueba_sumas
	FIRMA=$(O)/prueba_sumas,$(O)/prueba_sumas.sig,$(O)/prueba_firmantes VOR_PY=$(O)/prueba_vor.dat node prueba.mjs $< $(E)/datos/vor.dat $(E)/datos/simbolos.dat $(SATS)
clean:
	rm -rf $(O)
.PHONY: all test clean
