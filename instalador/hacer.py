#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Junta el instalador en un solo archivo: hacer.py pagina.html nucleo.js radio.wasm vor.dat simbolos.dat salida.html"""
import base64, json, sys
from pathlib import Path
p, n, w, v, sb, s = sys.argv[1:]
FIRM = Path(__file__).resolve().parent.parent / "keys/allowed_signers"       # la clave pública de las releases, si ya está
lee = lambda x: open(x, encoding="utf-8").read()
b = lambda x: base64.b64encode(open(x, "rb").read()).decode()
h = lee(p)
for k, t in (("/*@NUCLEO@*/", lee(n).split("//EXPORTA")[0]), ("@WASM@", b(w)), ("@VOR@", b(v)), ("@SIMB@", b(sb)), ("@AIP@", json.dumps(lee(Path(__file__).resolve().parent.parent / "tools/navaids/aip_es.txt"))), ("@FIRMANTES@", json.dumps(lee(FIRM) if FIRM.exists() else ""))):
    assert h.count(k) == 1, k
    h = h.replace(k, t)
open(s, "w", encoding="utf-8").write(h)
print(s, len(h) // 1024, "KB")
