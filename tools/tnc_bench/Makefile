# Banco de pruebas APRS en PC. APRS_CORE: copia local de https://github.com/EA7JRS/aprs-core
APRS_CORE ?= ../../../aprs-core
CC ?= gcc
SRC = $(addprefix $(APRS_CORE)/src/,ax25.c fx25.c il2p.c rs8.c aprs_fmt.c)
tnc_bench: tnc_bench.c $(SRC)
	$(CC) -O3 -Wall -Wextra -Wno-unused-parameter -I $(APRS_CORE)/src -o $@ tnc_bench.c $(SRC) -lm
clean:
	rm -f tnc_bench
.PHONY: clean
