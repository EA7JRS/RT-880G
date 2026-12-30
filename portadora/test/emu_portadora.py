#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""La portadora de calibración en el Cortex-M4 emulado, con los chips del diagnóstico (diag/test/emu.py) y sus
propias reglas, escritas aparte de src/policy.c: solo puede emitir con el amplificador de la placa sin polarizar
(0x36 = 0x0080), sin micrófono (0x30 = 0xC1FA), por una sola puerta de TX, en 144-146 o 430-440 MHz y 30 s como mucho.
Uso: emu_portadora.py build/rt880g-portadora.bin"""
import os, re, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../diag/test"))
import emu
from emu import Machine, Violation, values

MHZ = 8_000_000                     # ciclos por segundo: el reloj del diagnóstico


class BKcal(emu.BK):
    def write(s, reg, val):
        if s.name == "A" and reg in (0x30, 0x33, 0x36):
            if reg == 0x36 and val not in (0x007F, 0x0080): raise Violation(f"A: 0x36={val:04X}: polariza el amplificador")
            if reg == 0x30 and val & 0x0E and val != 0xC1FA: raise Violation(f"A: 0x30={val:04X}: TX con micrófono o modulación")
            if reg == 0x33 and val & 0x0C and val not in (0x0008, 0x0004): raise Violation(f"A: 0x33={val:04X}: puertas de TX")
            s.writes.append((reg, val)); s.reg[reg] = val
            r = s.reg; tx = r.get(0x30, 0) == 0xC1FA        # la nuestra (el valor sucio de partida lo vigila emu.BK)
            if tx:
                hz = (r.get(0x39, 0) << 16 | r.get(0x38, 0)) * 10
                if not (144e6 <= hz <= 146e6 or 430e6 <= hz <= 440e6): raise Violation(f"emite en {hz} Hz")
                if reg == 0x30 and r.get(0x36) != 0x0080: raise Violation("emite con 0x36 distinto de 0x0080")
                if reg == 0x30 and (r.get(0x33, 0) & 0x0C) != (0x04 if hz >= 260e6 else 0x08): raise Violation("puerta de TX de otra banda")
                if s.tx_desde is None: s.tx_desde = s.m.cyc; s.tx_hz = hz
            elif s.tx_desde is not None:
                s.tx_largo = max(s.tx_largo, s.m.cyc - s.tx_desde); s.tx_desde = None
            return
        super().write(reg, val)
        if s.name == "A": s.reg[0x0C] = s.m.enganche     # el reset del chip lo borraría


def main():
    path = sys.argv[1]
    image = open(path, "rb").read()
    assert len(image) == 246 * 1024, "tamaño de la imagen"
    nm = subprocess.run(["arm-none-eabi-nm", os.path.join(os.path.dirname(path), "portadora.elf")], capture_output=True, text=True, check=True).stdout
    sym = {n: int(a, 16) & ~1 for a, _, n in re.findall(r"^(\w+) (\w) (\w+)$", nm, re.M)}
    emu.BK = BKcal
    Machine.enganche = 0x0200
    m = Machine(image, sym, skip_lcd=False, dirty=True, step=400)
    for bk in (m.bka, m.bkb): bk.tx_desde = None; bk.tx_largo = 0
    m.enganche = m.bka.reg[0x0C] = 0x0200        # el sintetizador enganchado
    ok = lambda t: print("  bien:", t)
    m.run(b"LISTO\r\n")
    assert m.bka.tx_desde is None, "emite al arrancar"
    ok("arranca sin emitir")
    for hz in (100000000, 147000000, 429990000, 446000000, 28500000):
        v = values(m.order(b"T%d" % hz)); assert v.get("error") == "solo 144-146 o 430-440 MHz" and m.bka.tx_desde is None, (hz, v)
    ok("fuera de 144-146 y 430-440 MHz: no emite")
    for hz, puerta in ((145500000, 0x08), (433500000, 0x04)):
        v = values(m.order(b"T%d" % hz)); assert v.get("portadora") == "si" and v.get("hz") == str(hz), v
        assert m.bka.tx_desde is not None and m.bka.reg[0x33] == puerta and m.bka.reg[0x36] == 0x0080
        v = values(m.order(b"X")); assert v.get("portadora") == "parada" and m.bka.tx_desde is None, v
        assert m.bka.reg[0x36] == 0x007F and m.bka.reg[0x30] == 0 and m.bka.reg[0x33] == 0
    ok("portadora en 145,5 y 433,5 MHz, PA apagado; X la para")
    m.enganche = m.bka.reg[0x0C] = 0             # sin enganche: no emite
    v = values(m.order(b"T145500000")); assert v.get("portadora") == "parada" and m.bka.tx_desde is None, v
    m.enganche = m.bka.reg[0x0C] = 0x0200
    ok("con el sintetizador sin enganchar, para")
    m.order(b"T145500000")
    t0 = m.cyc
    m.run(b"motivo=30 s", limit=4_000_000_000)
    assert m.bka.tx_desde is None and 29 * MHZ <= m.bka.tx_largo <= 31 * MHZ, m.bka.tx_largo / MHZ
    ok(f"se para sola a los {m.bka.tx_largo / MHZ:.1f} s")
    m.order(b"T433500000"); m.rxq += b"q"; m.run(b"motivo=orden")
    assert m.bka.tx_desde is None
    ok("cualquier otra tecla la para")
    print("portadora de calibración: todo correcto")


if __name__ == "__main__":
    main()
