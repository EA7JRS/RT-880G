#!/bin/bash
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# El APRS de 1200 con señal débil: la radio contra Dire Wolf, con el WA8LMF TNC Test CD y ruido añadido.
#   debil.sh rx <pista.raw> "<ruidos>"      p. ej.  debil.sh rx t1.raw "0 3000 6000 9000 12000"
#   debil.sh tx <pista.raw> "<ruidos>"      las 200 primeras tramas distintas de la pista, emitidas con cada FEC
# pista.raw: 48 000 muestras por segundo, mono, 16 bits (el CD no va en el repositorio: tiene dueño).
# ATEST: el atest de Dire Wolf (https://github.com/wb2osz/direwolf, compilado aparte). Sin él, solo sale la radio.
# Correctas: las que alguno de los decodificadores lee igual en el audio sin ruido. Entre paréntesis, las que no.
set -e
cd "$(dirname "$0")"
make -s radio_bench afsk_bench
ATEST=${ATEST:-/tmp/dwb/src/atest}
T=$(mktemp -d); trap 'rm -rf $T' EXIT
dw() { [ -x "$ATEST" ] && "$ATEST" $2 "$1" 2>&1 | sed 's/\x1b\[[0-9;]*m//g' | grep -aP '^\[\d+(\.\d+)?\] ' | sed -E 's/^\[[0-9.]+\] //' || true; }
cuenta() { python3 -I - "$T/ref.txt" "$@" <<'P'
import re, sys
def norm(x):
    x = re.sub(rb'<0x([0-9a-f]{2})>', lambda m: bytes([int(m.group(1), 16)]), x)
    return x.rstrip(b'\r\n ').replace(b'\n', b' ').replace(b'\t', b' ').replace(b'\r', b' ').rstrip()
ref = set(norm(x) for x in open(sys.argv[1], 'rb').read().split(b'\n') if x)
out = []
for f in sys.argv[2:]:
    L = [norm(x) for x in open(f, 'rb').read().split(b'\n') if x]
    ok = sum(1 for x in L if x in ref)
    out.append(f"{ok} ({len(L) - ok})" if len(L) - ok else f"{ok}")
print(" | ".join(out))
P
}
radio() { ./afsk_bench rx "$1" lista 2>/dev/null | cut -f2; }
case "$1" in
rx)
	./afsk_bench ruido "$2" $T/x.wav 0 7; tail -c +45 $T/x.wav > $T/x.raw
	{ radio $T/x.wav; ./radio_bench $T/x.raw modem lista 2>/dev/null | cut -f2; ./radio_bench $T/x.raw mcu lista 2>/dev/null | cut -f2; dw $T/x.wav "-P A+"; dw $T/x.wav "-P A+ -F 1"; dw $T/x.wav ""; } > $T/ref.txt
	echo "| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |"
	echo "|---|---|---|---|---|---|"
	for n in $3; do
		./afsk_bench ruido "$2" $T/x.wav $n 7; tail -c +45 $T/x.wav > $T/x.raw
		radio $T/x.wav > $T/a.txt; ./radio_bench $T/x.raw modem lista 2>/dev/null | cut -f2 > $T/b.txt; ./radio_bench $T/x.raw mcu lista 2>/dev/null | cut -f2 > $T/c.txt
		dw $T/x.wav "" > $T/d.txt; dw $T/x.wav "-P A+ -F 1" > $T/e.txt
		echo "| $n | $(cuenta $T/a.txt $T/b.txt $T/c.txt $T/d.txt $T/e.txt) |"
	done ;;
tx)
	radio "$2" | awk 'length($0) < 120 && !v[$0]++' | head -200 > $T/ref.txt
	echo "$(wc -l < $T/ref.txt) tramas distintas" >&2
	echo "| Ruido | Lee | AX.25 | FX.25 16 | FX.25 32 | FX.25 64 | IL2P+CRC |"
	echo "|---|---|---|---|---|---|---|"
	for f in 0 1 2 3 4; do ./afsk_bench tx $T/ref.txt $f $T/f$f.wav $4 2>/dev/null; done
	for n in $3; do
		for f in 0 1 2 3 4; do ./afsk_bench ruido $T/f$f.wav $T/x.wav $n $((f + 3)); radio $T/x.wav > $T/r$f.txt; dw $T/x.wav "-P A+ -F 1" > $T/w$f.txt; done
		echo "| $n | la radio | $(cuenta $T/r0.txt $T/r1.txt $T/r2.txt $T/r3.txt $T/r4.txt) |"
		[ -x "$ATEST" ] && echo "| | Dire Wolf | $(cuenta $T/w0.txt $T/w1.txt $T/w2.txt $T/w3.txt $T/w4.txt) |"
	done ;;
*) sed -n 4,9p "$0"; exit 2 ;;
esac
