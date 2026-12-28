#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Lo que ocupa de verdad la emisora en la flash del AT32F423: tamano.py r.elf web.o fsk48.o [drivers.elf]

r.elf es la emisora enlazada para el Cortex-M4 con --gc-sections, con las funciones que exporta sim/web.c como
raíces: así solo cuenta lo que se usa (la suma de los .o, que daba antes `make tamano`, cuenta también lo que el
enlazador quita). De ahí se resta lo que es del simulador (web.c, fsk48.c y sus VOR de muestra). drivers.elf es el
diagnóstico (diag/): sus drivers, el arranque y su propio main, como cota de lo que pondrá la placa."""
import subprocess, sys
APP = 251904      # 246 bloques de 1 KB tras el cargador de Radtel


def syms(f):
    r = {}
    for l in subprocess.run(["arm-none-eabi-nm", "-S", f], capture_output=True, text=True, check=True).stdout.splitlines():
        p = l.split()
        if len(p) == 4: r[p[3]] = (p[2], int(p[1], 16))      # con LTO: «vor_dat.lto_priv.0», se mira el nombre
    return r


def flash(f):
    t = 0
    for l in subprocess.run(["arm-none-eabi-size", "-A", f], capture_output=True, text=True, check=True).stdout.splitlines():
        p = l.split()
        if len(p) >= 2 and p[0] in (".text", ".rodata", ".data", ".ARM.exidx", ".vectors", ".isr_vector"): t += int(p[1])
    return t


if sys.argv[1] == "--raices":      # las funciones que exporta sim/web.c, como -Wl,-u,nombre
    import re
    print(" ".join("-Wl,-u," + n for n in re.findall(r"WEB\(\w+\)\s+[\w\s*]*?\**(\w+)\(", open(sys.argv[2]).read()))); sys.exit(0)
elf, *sim = sys.argv[1:4]
drv = sys.argv[4] if len(sys.argv) > 4 else None
vivo = syms(elf)
fuera = set().union(*(syms(o) for o in sim))
simul = sum(s for n, (t, s) in vivo.items() if t in "TtRrDd" and n.split(".")[0] in fuera)
emis = flash(elf) - simul
print(f"emisora (enlazada, sin el simulador): {emis:7d} B")
total = emis
if drv:
    d = flash(drv); total += d
    print(f"drivers y arranque (diag, cota):       {d:7d} B")
print(f"total estimado:                        {total:7d} B de {APP} ({100 * total / APP:.1f} %), libres {APP - total} B")
sys.exit(1 if total > APP else 0)
