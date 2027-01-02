# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Núcleo de señal: pruebas en el PC y medidas para el Cortex-M4.
#   make test     copias intactas, pruebas de WAVE-X+, tolerancia de reloj
#   make medir    flash, RAM e instrucciones por muestra (arm-none-eabi-gcc y unicorn)
O := build
S := wavexplus/src
T := wavexplus/tests
CC := gcc
HF := -O2 -Wall -Wextra -Wno-unused-parameter -I$(S) -Iport/src
AX := $(S)/ax25.c $(S)/fx25.c $(S)/il2p.c

test: copias originales declinacion vor reloj ecual afsk12 afsk300 dschf acars
ecual: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -o $(O)/ecual test/ecual.c src/ecual.c -lm && ./$(O)/ecual
copias:
	sh sincronizar.sh --comprobar

originales: | $(O)
	$(CC) $(HF) -o $(O)/adsp $(T)/adsp_test.c $(S)/adsp.c -lm && ./$(O)/adsp
	$(CC) $(HF) -o $(O)/aprs $(T)/aprs_test.c $(T)/aprs_fmt_test.c $(AX) $(S)/afsk.c $(S)/fsk48.c $(S)/aprs_fmt.c -lm && ./$(O)/aprs
	$(CC) $(HF) -o $(O)/aprs_vectores $(T)/aprs_vectors_test.c $(AX) $(S)/aprs_fmt.c -lm && ./$(O)/aprs_vectores $(T)/aprs.tsv
	$(CC) $(HF) -o $(O)/gps $(T)/gps_test.c $(S)/gps.c && ./$(O)/gps
	$(CC) $(HF) -o $(O)/geo $(T)/geo_test.c $(S)/geo.c -lm && cd wavexplus && ../$(O)/geo
	$(CC) $(HF) -o $(O)/region $(T)/region_test.c $(S)/region.c && ./$(O)/region
	$(CC) $(HF) -o $(O)/bandplan $(T)/bandplan_test.c $(S)/bandplan.c && ./$(O)/bandplan > /dev/null
	$(CC) $(HF) -o $(O)/fsk48 $(T)/fsk48_test.c $(S)/fsk48.c $(AX) -lm && ./$(O)/fsk48
	$(CC) $(HF) -o $(O)/elt $(T)/elt_test.c $(S)/analog.c -lm && ./$(O)/elt
	$(CC) $(HF) -o $(O)/cwkeyer $(T)/cwkeyer_test.c $(S)/cwkeyer.c && ./$(O)/cwkeyer
	$(CC) $(HF) -o $(O)/tonefind $(T)/tonefind_test.c $(S)/tonefind.c -lm && ./$(O)/tonefind
	$(CC) $(HF) -o $(O)/same $(T)/same_test.c $(S)/same.c $(S)/mini.c && ./$(O)/same
	$(CC) $(HF) -o $(O)/dsc $(T)/dsc_test.c $(S)/dsc.c -lm && ./$(O)/dsc
	$(CC) $(HF) -o $(O)/b406 $(T)/b406_test.c $(S)/b406.c $(S)/dsc.c -lm && ./$(O)/b406 -c
	$(CC) $(HF) -o $(O)/rds $(T)/rds_test.c $(S)/rds.c && ./$(O)/rds
	$(CC) $(HF) -o $(O)/ibp $(T)/ibp_test.c $(S)/ibp.c && ./$(O)/ibp
	$(CC) $(HF) -o $(O)/pocsag $(T)/pocsag_test.c $(S)/pocsag.c $(S)/mini.c && ./$(O)/pocsag
	python3 -I $(T)/flex_gen.py $(O)/flex_casos
	$(CC) $(HF) -Dpager_add=pocsag_pager_add -c -o $(O)/flex_pocsag.o $(S)/pocsag.c
	$(CC) -O1 -w -Iport/src -I$(S) -DFLEX_DEDUP=0 -o $(O)/flex $(T)/flex_test.c $(O)/flex_pocsag.o && ./$(O)/flex $(O)/flex_casos
	$(CC) $(HF) -w -o $(O)/sstv $(T)/sstv_test.c $(S)/sstv.c -lm && ./$(O)/sstv
	$(CC) $(HF) -o $(O)/sinad $(T)/sinad_test.c $(S)/sinad.c -lm && ./$(O)/sinad
	$(CC) $(HF) -DSATS_TEST -o $(O)/sats $(T)/sats_test.c $(S)/sats.c $(S)/sgp4.c -lm && ./$(O)/sats
	$(CC) $(HF) -o $(O)/tle $(T)/tle_blob_test.c $(S)/sats.c $(S)/sgp4.c -lm && ./$(O)/tle
	$(CC) $(HF) -o $(O)/ssdv $(T)/ssdv_test.c $(S)/ssdv.c $(S)/rs8.c -lm && ./$(O)/ssdv

# El VOR es propio: WAVE-X+ no lo tiene
vor: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -I$(S) -Iport/src -c src/vor.c -o $(O)/vor.o
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -c src/vorid.c -o $(O)/vorid.o
	$(CC) -O2 -w -fsanitize=address,undefined -Isrc -o $(O)/vor test/vor.c $(O)/vor.o $(O)/vorid.o -lm && ./$(O)/vor
	$(CC) -O2 -w -Isrc -I$(S) -Iport/src -o $(O)/vorid test/vorid.c src/vorid.c $(S)/analog.c -lm && ./$(O)/vorid

# El AFSK 1200 de señal débil también: WAVE-X+ tiene el suyo a 8 kHz (afsk.c)
afsk12: | $(O)
	python3 ../tools/afsk12_tablas.py | cmp - src/afsk12_tab.h
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -I$(S) -c src/afsk12.c -o $(O)/afsk12.o
	$(CC) -O2 -Wall -Wextra -Werror -Wshadow -fsanitize=address,undefined -Isrc -I$(S) -c test/afsk12.c -o $(O)/afsk12_t.o
	$(CC) -O2 -w -fsanitize=address,undefined -I$(S) -o $(O)/afsk12 $(O)/afsk12_t.o $(O)/afsk12.o $(AX) -lm && ./$(O)/afsk12

# El APRS de 300 bd de onda corta: WAVE-X+ lo retiró en su 2.1.22 y aquí sigue
afsk300: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -I$(S) -c src/afsk300.c -o $(O)/afsk300.o
	$(CC) -O2 -Wall -Wextra -Werror -Wshadow -fsanitize=address,undefined -Isrc -I$(S) -o $(O)/afsk300 test/afsk300.c $(O)/afsk300.o $(AX) -lm && ./$(O)/afsk300

acars: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -c src/acars.c -o $(O)/acars.o
	$(CC) -O2 -Wall -Wextra -Werror -Wno-stringop-truncation -fsanitize=address,undefined -Isrc -o $(O)/acars test/acars.c $(O)/acars.o -lm && ./$(O)/acars

RJ = $(CC) -O2 -w -I$(S) -Iport/src -DCASO=$(1) -o $(O)/reloj$(1) test/reloj.c src/reloj_audio.c $(2) -lm && ./$(O)/reloj$(1)
reloj: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -o $(O)/reloj_audio test/reloj_audio.c src/reloj_audio.c -lm && ./$(O)/reloj_audio
	$(call RJ,1,$(AX) $(S)/afsk.c $(S)/fsk48.c $(S)/aprs_fmt.c $(T)/aprs_fmt_test.c)
	$(call RJ,2,$(S)/same.c)
	$(call RJ,3,$(S)/dsc.c)
	$(call RJ,4,$(S)/pocsag.c)
	$(call RJ,5,$(S)/b406.c $(S)/dsc.c)
	$(call RJ,6,$(S)/fsk48.c $(AX))
	$(call RJ,7,$(S)/tonefind.c)
	$(call RJ,8,$(S)/analog.c)
	$(call RJ,9,$(S)/analog.c)

medir: | $(O)
	python3 test/medir.py

$(O):
	mkdir -p $(O)
clean:
	rm -rf $(O)
# DSC de onda media y corta (propio): DSCHF_GRAB=carpeta con grabaciones *.raw a 8 kHz para leerlas además
dschf: | $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -Wshadow -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc -I$(S) -Iport/src -c src/dschf.c -o $(O)/dschf.o
	$(CC) -O2 -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined -Isrc -I$(S) -Iport/src -o $(O)/dschf test/dschf.c $(O)/dschf.o $(S)/dsc.c -lm && ./$(O)/dschf

.PHONY: dschf afsk12 afsk300 ecual test vor copias originales reloj medir clean
declinacion:
	mkdir -p $(O)
	$(CC) -O2 -Wall -Wextra -Werror -Iwavexplus/src -Iport/src -o $(O)/declinacion test/declinacion.c wavexplus/src/geo.c wavexplus/src/fmath.c -lm && ./$(O)/declinacion
.PHONY: declinacion
