#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""FSK 4800 con ruido: la radio (g3ruh_muestras de afsk12.c) contra la DM-32 (fsk48.c de WAVE-X+).
  cmp4800.py tramas.txt [ruidos]      tramas.txt: TNC2, una por línea (p. ej. las 200 primeras distintas de la pista 1)
Emite cada trama con la radio en AX.25 y en IL2P+CRC (24 000 muestras/s, 16 384 de pico), suma ruido blanco gaussiano
(semilla fija) y cuenta las tramas que lee cada una igual que las emitidas; entre paréntesis, las que no."""
import os, subprocess, sys, tempfile
import numpy as np
D = os.path.dirname(os.path.abspath(__file__))
subprocess.run(["make", "-s", "-C", D, "fsk_bench", "dm32_fsk"], check=True)
tramas = sys.argv[1]
ruidos = [int(x) for x in (sys.argv[2] if len(sys.argv) > 2 else "0 6000 8000 10000 11000 12000").split()]
ref = set(l.rstrip("\n") for l in open(tramas, encoding="latin1") if l.strip())
def cuenta(b):
    L = [l for l in b.decode("latin1").split("\n") if l]
    ok = sum(1 for l in L if l in ref)
    return "%d (%d)" % (ok, len(L) - ok) if len(L) - ok else str(ok)
with tempfile.TemporaryDirectory() as t:
    print("| Ruido | AX.25: radio | AX.25: DM-32 | IL2P+CRC: radio | IL2P+CRC: DM-32 |\n|---|---|---|---|---|")
    x = {}
    for fec in (0, 4):
        subprocess.run([D + "/fsk_bench", "txl", "4800", tramas, t + "/tx%d.raw" % fec, str(fec)], check=True, capture_output=True)
        x[fec] = np.fromfile(t + "/tx%d.raw" % fec, dtype=np.int16).astype(np.float64)
    for n in ruidos:
        c = []
        for fec in (0, 4):
            y = x[fec] + np.random.default_rng(7 + fec).normal(0, n, len(x[fec]))
            np.clip(y, -32768, 32767).astype(np.int16).tofile(t + "/y.raw")
            c.append(cuenta(subprocess.run([D + "/fsk_bench", "rx", t + "/y.raw", "4800"], capture_output=True).stdout))
            c.append(cuenta(subprocess.run([D + "/dm32_fsk", t + "/y.raw"], capture_output=True).stdout))
        print("| %d | %s |" % (n, " | ".join(c)), flush=True)
