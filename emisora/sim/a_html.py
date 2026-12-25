#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Mete el programa dentro de la página, para que sea un solo archivo. Uso: a_html.py plantilla.html radio.wasm salida.html"""
import base64, sys
b = base64.b64encode(open(sys.argv[2], "rb").read()).decode()
s = open(sys.argv[1], encoding="utf-8").read()
assert s.count("@WASM@") == 1
open(sys.argv[3], "w", encoding="utf-8").write(s.replace("@WASM@", b))
