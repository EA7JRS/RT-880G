#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Un archivo como tabla de C. Uso: a_h.py archivo nombre salida.h"""
import sys
b = open(sys.argv[1], "rb").read()
open(sys.argv[3], "w").write(f"static const unsigned char {sys.argv[2]}[{len(b)}] = {{" + ",".join(map(str, b)) + "};\n")
