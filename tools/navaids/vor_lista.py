#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""VOR de la península, Baleares, Canarias, Madeira y vecinos, del vor.csv de la app Android (OurAirports, dominio público):
    vor_lista.py vor.csv emisora/src/vor_lista.c
Se cambian dos frecuencias y se quita Albacete, que no cuadran con el AIP de ENAIRE, ENR 4.1 (AIRAC 10/26)."""
import sys, unicodedata
filas = []
for l in open(sys.argv[1], encoding="utf-8"):
    if l[0] == "#": continue
    i, nom, _, khz, la, lo, _, pais = l.rstrip("\n").split(";")
    la, lo, khz = float(la), float(lo), int(khz)
    if not (27 <= la <= 45 and -19 <= lo <= 5.5) or len(i) > 3 or not 108000 <= khz <= 117950: continue
    if pais == "ES" and nom.startswith("Albacete"): continue
    if pais == "ES" and nom.split()[0] in ("Reus", "Getafe"):
        khz = 116850 if nom.startswith("Reus") else 112050
    nom = unicodedata.normalize("NFKD", nom).encode("ascii", "ignore").decode().upper()[:13].strip()
    filas.append((i, nom, khz // 50, round(la * 1e5), round(lo * 1e5)))
filas.sort()
with open(sys.argv[2], "w") as f:
    f.write("/* Copyright (C) 2026 Manuel - EA7JRS\n * SPDX-License-Identifier: GPL-3.0-or-later */\n"
            "/* Hecho por tools/navaids/vor_lista.py. Datos: OurAirports, dominio público. */\n#include \"radioguia.h\"\n"
            "const vor_est_t vor_lista[] = {\n")
    for r in filas: f.write('\t{ "%s", "%s", %d, %d, %d },\n' % r)
    f.write("};\nconst int n_vor_lista = sizeof vor_lista / sizeof vor_lista[0];\n")
print(len(filas), "VOR")
