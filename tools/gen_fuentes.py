#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fuentes de la pantalla: 4 bits de cobertura por punto, recortadas a cada letra. Uso: gen_fuentes.py salida.h
Barlow Condensed y Share Tech Mono (SIL OFL 1.1), las mismas de la app. Necesita Pillow."""
import os, sys
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fuentes")
TODO = "".join(chr(c) for c in range(32, 127)) + "\u00b0\u00b7"
NUM = " .:-+0123456789"
CARAS = [("letra12", "barlow_condensed_semibold.ttf", 12, TODO), ("letra15", "barlow_condensed_semibold.ttf", 15, TODO),
         ("letra18", "barlow_condensed_bold.ttf", 18, TODO), ("mono13", "share_tech_mono.ttf", 13, TODO),
         ("mono18", "share_tech_mono.ttf", 18, TODO), ("num28", "share_tech_mono.ttf", 28, NUM), ("num42", "share_tech_mono.ttf", 42, NUM)]

with open(sys.argv[1], "w") as f:
    f.write("/* Generado por tools/gen_fuentes.py. No editar.\n * Barlow Condensed (c) The Barlow Project Authors; Share Tech Mono (c) Carrois Type Design. SIL OFL 1.1. */\n")
    f.write("/* SPDX-License-Identifier: OFL-1.1 */\n#pragma once\n#include \"lienzo.h\"\n\n")
    total = 0
    for nombre, archivo, px, letras in CARAS:
        fu = ImageFont.truetype(os.path.join(AQUI, archivo), px)
        sube, baja = fu.getmetrics()
        datos, tabla = bytearray(), []
        for ch in sorted(letras):         # lienzo.c busca por mitades: han de ir en orden
            x0, y0, x1, y1 = fu.getbbox(ch) if ch != " " else (0, 0, 0, 0)
            w, h = x1 - x0, y1 - y0
            tabla.append((ord(ch), len(datos), w, h, x0, y0, round(fu.getlength(ch))))
            if not w or not h:
                continue
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=fu, fill=255)
            p = im.tobytes()
            for y in range(h):
                fila = [(v + 8) // 17 for v in p[y * w:(y + 1) * w]] + [0]
                datos += bytes(fila[i] << 4 | fila[i + 1] for i in range(0, w, 2))
        f.write(f"static const uint8_t {nombre}_b[] = {{{','.join(map(str, datos))}}};\n")
        f.write(f"static const glifo_t {nombre}_g[] = {{{','.join('{%d,%d,%d,%d,%d,%d,%d}' % (c, w, h, x, y, a, o) for c, o, w, h, x, y, a in tabla)}}};\n")
        f.write(f"__attribute__((unused)) static const fuente_t {nombre} = {{ {sube + baja}, {sube}, {len(tabla)}, {nombre}_g, {nombre}_b }};\n\n")
        total += len(datos) + 10 * len(tabla)
print(f"fuentes: {total} bytes")
