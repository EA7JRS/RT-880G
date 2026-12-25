#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pasa las capturas PPM a PNG, a doble tamaño y sin suavizar."""
import os, sys
from PIL import Image
os.makedirs(sys.argv[2], exist_ok=True)
for n in sorted(os.listdir(sys.argv[1])):
    if n.endswith(".ppm"):
        im = Image.open(os.path.join(sys.argv[1], n))
        im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(sys.argv[2], n[:-4] + ".png"))
