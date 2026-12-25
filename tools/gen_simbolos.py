#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Símbolos APRS para la pantalla, sacados de aprs_syms.h de WAVE-X+: solo los corrientes, para no gastar 64 KB.
Sin logotipos de marcas. Uso: gen_simbolos.py <aprs_syms.h> <aprs_symnames.h> salida.c"""
import re, sys
PRIM = "!#$&'(+-.:;<=>ACEHIKOPRSUWXY[^_abfghijklnorsuvy"
ALT = "!#&'-0>EJLNOPSTWZ^_ahjknsuvw"
s, nom = open(sys.argv[1]).read(), open(sys.argv[2]).read()
cab, cuerpo = s.split("aprs_sym_index", 1)
idx = [list(map(int, re.findall(r"\d+", g))) for g in re.findall(r"\{([\d,\s]+)\}", cuerpo)[:3]]
sims = re.findall(r"\{\s*\{([^}]*)\}\s*,\s*\{([^}]*)\}\s*,\s*\{([^}]*)\}\s*\}", cuerpo)
assert len(sims) == 192 and all(len(i) == 94 for i in idx), (len(sims), [len(i) for i in idx])
nombres = [re.findall(r'"[^"]*"|\b0\b', t) for t in re.findall(r"\{ (.*?) \}", nom[nom.index("names[2]"):], re.S)[:2]]
sal, tabla = [], []
for t, letras in ((0, PRIM), (1, ALT)):
    for c in sorted(set(letras)):
        k = idx[t][ord(c) - 33]
        if k == 255: continue
        tabla.append("{%d,%d}" % (t, ord(c))); sal.append("{{%s},{%s},{%s}}" % tuple(re.sub(r"[^0-9,]", "", x) for x in sims[k]))
with open(sys.argv[3], "w") as f:
    f.write("/* Generado por tools/gen_simbolos.py. No editar.\n * Símbolos APRS de github.com/hessu/aprs-symbols (Heikki Hannikainen, OH7LZB). Fuentes y licencias de cada uno en\n * tools/fuentes/COPYRIGHT-simbolos.md. */\n/* SPDX-License-Identifier: GPL-3.0-or-later */\n#include \"simbolos.h\"\n\n")
    f.write("const int n_simbolos = %d;\nconst uint8_t simbolo_clave[][2] = {%s};\nconst simbolo_t simbolos[] = {\n%s\n};\n" % (len(sal), ",".join(tabla), ",\n".join(sal)))
print("símbolos: %d, %d bytes" % (len(sal), len(sal) * 338))
