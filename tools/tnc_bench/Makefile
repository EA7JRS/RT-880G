# Bancos de pruebas APRS en el PC.
#   tnc_bench    el núcleo común: APRS_CORE = copia local de https://github.com/EA7JRS/aprs-core
#   radio_bench  el código de la radio: las copias de WAVE-X+ (core/wavexplus) y la emisora
#   fsk_bench    el módem FSK de la radio (4800 y 9600), para cruzarlo con Dire Wolf
#   afsk_bench   el APRS de 1200 con señal débil (afsk12), y debil.sh, que lo compara con Dire Wolf
#   dm32_fsk     el receptor FSK 4800 de la DM-32 (fsk48.c de WAVE-X+), para cmp4800.py
APRS_CORE ?= ../../../aprs-core
CC ?= gcc
SRC = $(addprefix $(APRS_CORE)/src/,ax25.c fx25.c il2p.c rs8.c aprs_fmt.c)
W = ../../core/wavexplus/src
E = ../../emisora/src
RADIO = $(addprefix $(W)/,afsk.c ax25.c fx25.c il2p.c rs8.c aprs_fmt.c gps.c geo.c fmath.c mini.c) $(addprefix $(E)/,aprs.c estaciones.c mensajes.c baliza.c trama.c)
FSK = $(E)/modem.c ../../core/src/afsk12.c ../../core/src/afsk300.c $(addprefix $(W)/,ax25.c fx25.c il2p.c rs8.c mini.c)
AFSK = afsk_bench.c $(E)/modem.c ../../core/src/afsk12.c ../../core/src/afsk300.c $(addprefix $(W)/,ax25.c fx25.c il2p.c rs8.c mini.c)
DM32 = dm32_fsk.c $(addprefix $(W)/,fsk48.c ax25.c fx25.c il2p.c rs8.c mini.c)
todo: radio_bench fsk_bench afsk_bench dm32_fsk
dm32_fsk: $(DM32)
	$(CC) -O2 -w -I $(W) -I ../../core/port/src -o $@ $(DM32)
afsk_bench: $(AFSK)
	$(CC) -O3 -w -I $(W) -I $(E) -I ../../core/src -o $@ $(AFSK) -lm
tnc_bench: tnc_bench.c $(SRC)
	$(CC) -O3 -Wall -Wextra -Wno-unused-parameter -I $(APRS_CORE)/src -o $@ tnc_bench.c $(SRC) -lm
radio_bench: radio_bench.c $(RADIO)
	$(CC) -O3 -Wall -Wextra -w -I $(W) -I $(E) -I ../../core/src -o $@ radio_bench.c $(RADIO) -lm
fsk_bench: fsk_bench.c $(FSK)
	$(CC) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -w -I $(W) -I $(E) -I ../../core/src -o $@ fsk_bench.c $(FSK) -lm
# con vigilancia de memoria: más lento, para pasar las pistas enteras una vez
radio_bench_san: radio_bench.c $(RADIO)
	$(CC) -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -w -I $(W) -I $(E) -I ../../core/src -o $@ radio_bench.c $(RADIO) -lm
clean:
	rm -f tnc_bench radio_bench radio_bench_san fsk_bench afsk_bench dm32_fsk
.PHONY: todo clean
