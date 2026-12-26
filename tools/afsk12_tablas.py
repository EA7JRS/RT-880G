#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Hace core/src/afsk12_tab.h: los filtros y los tonos del demodulador AFSK 1200 a 12 000 muestras por segundo.

    python3 tools/afsk12_tablas.py > core/src/afsk12_tab.h
"""
import math
import sys

FS, SPB = 12000, 10
NB = int(sys.argv[1]) if len(sys.argv) > 1 else 81
# FSK (G3RUH), a cinco muestras por bit: el paso-bajo. Raíz de coseno alzado: símbolos que dura y caída
G5_ANCHO = float(sys.argv[2]) if len(sys.argv) > 2 else 3.0
G5_CAIDA = float(sys.argv[3]) if len(sys.argv) > 3 else 0.8
FLO, FHI = 1014, 2386           # 1200 y 2200 Hz, con 0,155 de la velocidad a cada lado: estrecho va mejor
ANCHO, CAIDA = 2.4, 0.2         # la raíz de coseno alzado: símbolos que dura, y caída

banda = []
for i in range(NB):
    k = i - NB // 2
    banda.append((math.sin(2 * math.pi * FHI * k / FS) - math.sin(2 * math.pi * FLO * k / FS)) / (math.pi * k) if k else 2.0 * (FHI - FLO) / FS)


def rrc(ancho, caida, spb):
    """Raíz de coseno alzado de `ancho` símbolos, de suma 1"""
    n = int(ancho * spb) | 1
    h = []
    for i in range(n):
        t = (i - n // 2) / spb
        if abs(t) < 1e-9:
            v = 1 - caida + 4 * caida / math.pi
        elif abs(abs(t) - 1 / (4 * caida)) < 1e-9:
            v = caida / math.sqrt(2) * ((1 + 2 / math.pi) * math.sin(math.pi / (4 * caida)) + (1 - 2 / math.pi) * math.cos(math.pi / (4 * caida)))
        else:
            v = (math.sin(math.pi * t * (1 - caida)) + 4 * caida * t * math.cos(math.pi * t * (1 + caida))) / (math.pi * t * (1 - 16 * caida * caida * t * t))
        h.append(v)
    return [v / sum(h) for v in h]


bajo = rrc(ANCHO, CAIDA, SPB)
nl = len(bajo)
g5 = rrc(G5_ANCHO, G5_CAIDA, 5)


def q(v, b):
    return [int(round(x * (1 << b))) for x in v]


def fila(v, n=14):
    return "\n".join("\t" + ", ".join(str(x) for x in v[i:i + n]) + "," for i in range(0, len(v), n))


def tono(f, fn):
    return fila(q([fn(2 * math.pi * f * n / FS) for n in range(60)], 14), 12)


qb, ql, qg = q(banda, 14), q(bajo, 15), q(g5, 14)
assert sum(abs(x) for x in qg) * 65535 < 2 ** 31
# con el audio nivelado a 20 000 como mucho, las sumas caben en 32 bits
assert sum(abs(x) for x in qb) * 20000 < 2 ** 31 and sum(abs(x) for x in ql) * 24000 < 2 ** 31
print(f"""/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Tablas del demodulador AFSK 1200 a 12 000 muestras por segundo (afsk12.c). Las hace tools/afsk12_tablas.py: no se editan. */
#define A12_NB {NB}       /* paso-banda de {FLO} a {FHI} Hz, sin ventana (Q14) */
static const int16_t a12_banda[A12_NB] = {{
{fila(qb)}
}};
#define A12_NL {nl}       /* paso-bajo de las mezclas: raíz de coseno alzado de {ANCHO} símbolos y caída {CAIDA}, de suma 1 (Q15) */
static const int16_t a12_bajo[A12_NL] = {{
{fila(ql)}
}};
/* Los dos tonos, en 60 muestras: 6 ciclos de 1200 Hz y 11 de 2200 (Q14) */
static const int16_t a12_cm[60] = {{
{tono(1200, math.cos)}
}};
static const int16_t a12_sm[60] = {{
{tono(1200, math.sin)}
}};
static const int16_t a12_cs[60] = {{
{tono(2200, math.cos)}
}};
static const int16_t a12_ss[60] = {{
{tono(2200, math.sin)}
}};
#define G5_NB {len(qg)}        /* FSK a cinco muestras por bit: raíz de coseno alzado de {G5_ANCHO} símbolos y caída {G5_CAIDA}, de suma 1 (Q14) */
static const int16_t g5_bajo[G5_NB] = {{
{fila(qg)}
}};""")
