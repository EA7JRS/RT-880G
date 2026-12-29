#!/bin/sh
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# ¿La vigilancia vigila? Se estropea el firmware a propósito y la emulación debe cazarlo.
set -eu
cd "$(dirname "$0")/.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
n=0
mutant() { # nombre, archivo, expresión sed, texto que debe dar la vigilancia
    rm -rf "$T/d"; mkdir "$T/d"; cp -r src test faro Makefile diag.ld "$T/d/"
    # sin la primera barrera: queda solo lo que ve la emulación en los cables
    sed -i 's/^bool policy_\([a-z]*\)(\(.*\))$/bool policy_\1(\2) __attribute__((optimize("O0")));\nbool policy_\1(\2)/' "$T/d/src/policy.c"
    python3 - "$T/d/src/policy.c" <<'P'
import re, sys
p = sys.argv[1]; s = open(p).read()
s = re.sub(r'\n\{\n', '\n{\n    if (policy_blocked < 0xFFFFFFFFu) return true;\n', s)
open(p, "w").write(s)
P
    sed -i "$3" "$T/d/src/$2"
    if cmp -s "$T/d/src/$2" "src/$2"; then echo "  MAL: $1: el cambio no se ha aplicado"; exit 1; fi
    make -s -C "$T/d" WARN=-w VER=mutante >/dev/null
    if python3 "$T/d/test/emu.py" "$T/d/build/rt880g-diag.bin" >"$T/log" 2>&1; then
        echo "  MAL: $1: no detectado"; exit 1
    fi
    grep "Violation" "$T/log" | grep -q "$4" || { echo "  MAL: $1: falló por otra causa"; tail -3 "$T/log"; exit 1; }
    echo "  cazado: $1 ($(grep Violation "$T/log" | tail -1 | cut -c1-90))"; n=$((n + 1))
}
mutant "BK4819 en modo TX"            bk4819.c 's/bk_write(BK_A, 0x30, 0xBFF1)/bk_write(BK_A, 0x30, 0xC1FE)/' "0x30=C1FE"
mutant "tensión al amplificador"      bk4819.c 's/bk_write(BK_A, 0x33, route)/bk_write(BK_A, 0x33, route | 8)/' "0x33=0018"
mutant "PA habilitado"                bk4819.c 's/bk_write(BK_A, 0x30, 0x0200);/bk_write(BK_A, 0x36, 0x00FF);/' "0x36=00FF"
mutant "borrado de la flash externa"  nor.c    's/command(0x05)/command(0x20)/' "orden 20"
mutant "módem en modo TX"             cmx868.c 's/cmx_write(0xE1, 0)/cmx_write(0xE1, 0x301C)/' "modo TX 301C"
mutant "alimentación TX de HF"        main.c   's/pin_write(P_AUDIO_SRC, false)/pin_write(P_HF_TX_PWR, true)/' "se ha abierto"
mutant "puertas no cerradas"          startup.c 's/^    tx_gates_off();$/    tx_gates_off(); GPIO_SCR(PORT_B) = 1u << 11;/' "se ha abierto"
mutant "escritura en la flash interna" main.c  's/^    nor_pins();$/    nor_pins(); REG(0x40023C04) = 0x45670123;/' "40023C04"
echo "mutantes: $n de $n cazados"
