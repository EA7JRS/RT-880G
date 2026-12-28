#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Símbolos APRS para la pantalla, sacados de aprs_syms.h de WAVE-X+ (tools/aprs-symbols): solo los corrientes y sin
logotipos de marcas. Van en la flash externa, no en el firmware: los carga el instalador, como los VOR.
Uso: gen_simbolos.py <aprs_syms.h> emisora/datos/simbolos.dat. El formato está en emisora/src/simb.h."""
import re, struct, sys, zlib
PRIM = "!#$&'(+-.:;<=>ACEHIKOPRSUWXY[^_abfghijklnorsuvy"
ALT = "!#&'-0>EJLNOPSTWZ^_ahjknsuvw"
s = open(sys.argv[1]).read()
cab, cuerpo = s.split("aprs_sym_index", 1)
idx = [list(map(int, re.findall(r"\d+", g))) for g in re.findall(r"\{([\d,\s]+)\}", cuerpo)[:3]]
sims = re.findall(r"\{\s*\{([^}]*)\}\s*,\s*\{([^}]*)\}\s*,\s*\{([^}]*)\}\s*\}", cuerpo)
assert len(sims) == 192 and all(len(i) == 94 for i in idx), (len(sims), [len(i) for i in idx])
claves, recs = b"", b""
for t, letras in ((0, PRIM), (1, ALT)):
    for c in sorted(set(letras)):
        k = idx[t][ord(c) - 33]
        if k == 255: continue
        col, alfa, px = (list(map(int, re.findall(r"\d+", x))) for x in sims[k])
        assert len(col) == 16 and len(alfa) == 16 and len(px) == 288
        claves += bytes([t, ord(c)]); recs += struct.pack("<16H", *col) + bytes(alfa) + bytes(px)
n = len(claves) // 2
d = claves + recs
c = struct.pack("<4sHHII", b"SIMB", 1, n, 0, zlib.crc32(d))
d = c + struct.pack("<I", zlib.crc32(c)) + d
assert len(d) <= 16 * 4096
open(sys.argv[2], "wb").write(d)
print("símbolos: %d, %d bytes" % (n, len(d)))
