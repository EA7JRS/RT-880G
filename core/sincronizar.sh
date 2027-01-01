#!/bin/sh
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Copia de WAVE-X+ los módulos de señal, sin cambiarlos.
#   core/sincronizar.sh <carpeta de wavexplus>   copia y anota el commit y las sumas
#   core/sincronizar.sh --comprobar              falla si alguien ha editado una copia aquí
set -eu
aqui=$(cd "$(dirname "$0")" && pwd)
dst=$aqui/wavexplus
if [ "${1:-}" = --comprobar ]; then
	cd "$dst"
	sed -n '/^[0-9a-f]\{64\} /p' ORIGEN.txt | sha256sum -c --quiet
	hay=$(find src tests -type f | wc -l); son=$(grep -c '^[0-9a-f]\{64\} ' ORIGEN.txt)
	[ "$hay" -eq "$son" ] || { echo "hay $hay archivos y ORIGEN.txt anota $son"; exit 1; }
	echo "copias de WAVE-X+: $son archivos sin cambios"; exit 0
fi
org=${1:?uso: sincronizar.sh <carpeta de wavexplus> | --comprobar}
org=$(cd "$org" && pwd)		# (absoluta: abajo se cambia de carpeta)
[ -f "$org/src/aprs_fmt.c" ] || { echo "no es WAVE-X+: $org"; exit 1; }
[ -z "$(git -C "$org" status --porcelain -- src tests)" ] || { echo "hay cambios sin guardar en $org"; exit 1; }
SRC="adsp.c adsp.h afsk.c afsk.h ax25.c ax25.h fx25.c fx25.h il2p.c il2p.h aprs_fmt.c aprs_fmt.h fsk48.c fsk48.h txq.h
 analog.c analog.h cwkeyer.c cwkeyer.h tonefind.c tonefind.h same.c same.h same_tab.h dsc.c dsc.h b406.c b406.h imgmem.h
 aprs_symnames.h inbox.h rds.c rds.h pocsag.c pocsag.h flex.c flex.h sstv.c sstv.h mini.c mini.h
 gps.c gps.h geo.c geo.h fmath.c fmath.h wmm_cof.h region.c region.h bandplan.c bandplan.h
 sinad.c sinad.h sgp4.c sgp4.h sats.c sats.h coldram.h ssdv.c ssdv.h rs8.c rs8.h ibp.c ibp.h mdc_names.h asl.h"
TST="adsp_test.c aprs_test.c aprs_fmt_test.c fsk48_test.c elt_test.c cwkeyer_test.c tonefind_test.c same_test.c dsc_test.c
 b406_test.c rds_test.c pocsag_test.c flex_test.c flex_gen.py sstv_test.c aprs_vectors_test.c aprs.tsv gps_test.c geo_test.c locator.csv region_test.c bandplan_test.c
 sinad_test.c sats_test.c tle_blob_test.c ssdv_test.c ssdv_vec.h ibp_test.c asl_test.c"
rm -rf "$dst/src" "$dst/tests"; mkdir -p "$dst/src" "$dst/tests"
for f in $SRC; do cp "$org/src/$f" "$dst/src/"; done
for f in $TST; do cp "$org/tests/$f" "$dst/tests/"; done
cd "$dst"
{
	echo "Copias sin cambios de https://github.com/EA7JRS/wavexplus (GPL-3.0-or-later)."
	echo "commit $(git -C "$org" rev-parse HEAD)"
	echo "No se editan aquí: el cambio se hace en WAVE-X+ y se vuelve a ejecutar core/sincronizar.sh."
	echo
	find src tests -type f | LC_ALL=C sort | xargs sha256sum
} > ORIGEN.txt
echo "copiado"
