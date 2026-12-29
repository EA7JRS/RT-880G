#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""El faro de faro_fabrica.py es el que compila diag/ (make -C diag build/faro-fabrica.bin)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import faro_fabrica as f
raiz = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
b = open(os.path.join(raiz, "diag", "build", "faro-fabrica.bin"), "rb").read()
assert b == f.FARO, "faro_fabrica.py lleva otro faro: vuelve a generarlo"
assert f.FARO[:2] == b"\x72\xb6", "no empieza por cpsid i"
print("faro_fabrica: el faro es el de diag/")
