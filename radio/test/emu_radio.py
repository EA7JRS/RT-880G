#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Arranca la emisora REAL (build/rt880g-radio.bin) en el Cortex-M4 emulado del diagnóstico (diag/test/emu.py), con los
mismos chips simulados y las mismas reglas: ninguna orden puede transmitir ni escribir la flash. Además lee la
pantalla por el SPI de software y la guarda en PPM, y mide la pila que queda.
Uso: emu_radio.py build/rt880g-radio.bin [pantalla.ppm]"""
import os, re, struct, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "diag", "test"))
import emu
from emu import A_, B_, C_, Machine, Violation

STACK_MARK = 0x880DA7A5


class LCD:
    """ST7789 por SPI de software: CS PA15, SCK PB3, MOSI PB5, DC PC13. Ventana 2A/2B y datos tras 2C."""
    CS, SCK, MOSI, DC = (A_, 15), (B_, 3), (B_, 5), (C_, 13)

    def __init__(s, m):
        s.m = m; s.fb = [[0] * 240 for _ in range(320)]; s.n = s.sh = 0; s.cmd = None; s.args = []
        s.x0 = s.x1 = s.y0 = s.y1 = 0; s.x = s.y = 0; s.hi = None; s.madctl = None; s.on = False; s.pixels = 0

    def edge(s, pin, v):
        if pin == s.CS and v: s.n = s.sh = 0
        if pin != s.SCK or not v or s.m.level(s.CS): return
        s.sh = (s.sh << 1 | s.m.level(s.MOSI)) & 0xFF; s.n += 1
        if s.n < 8: return
        b, s.n, s.sh = s.sh, 0, 0
        if not s.m.level(s.DC):
            s.cmd, s.args, s.hi = b, [], None
            if b == 0x29: s.on = True
            if b == 0x2C: s.x, s.y = s.x0, s.y0
            return
        if s.cmd == 0x2C:
            if s.hi is None: s.hi = b; return
            if s.y <= s.y1 and s.y < 320 and s.x < 240: s.fb[s.y][s.x] = s.hi << 8 | b; s.pixels += 1
            s.hi = None; s.x += 1
            if s.x > s.x1: s.x = s.x0; s.y += 1
            return
        s.args.append(b)
        if s.cmd == 0x36 and len(s.args) == 1: s.madctl = b
        if s.cmd == 0x2A and len(s.args) == 4: s.x0, s.x1 = s.args[0] << 8 | s.args[1], s.args[2] << 8 | s.args[3]
        if s.cmd == 0x2B and len(s.args) == 4: s.y0, s.y1 = s.args[0] << 8 | s.args[1], s.args[2] << 8 | s.args[3]

    def drives(s, pin): return None

    def ppm(s, path):
        with open(path, "wb") as f:
            f.write(b"P6 240 320 255\n")
            for row in s.fb:
                for c in row: f.write(bytes(((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31)))


def main():
    path = sys.argv[1]
    image = open(path, "rb").read()
    assert len(image) == 246 * 1024, "tamaño de la imagen"
    elf = os.path.join(os.path.dirname(path), "radio.elf")
    nm = subprocess.run(["arm-none-eabi-nm", elf], capture_output=True, text=True, check=True).stdout
    sym = {n: int(a, 16) & ~1 for a, _, n in re.findall(r"^(\w+) (\w) (\w+)$", nm, re.M)}
    m = Machine(image, sym, skip_lcd=False)
    lcd = LCD(m); m.chips.append(lcd)
    out = m.run(b"solo recepcion", limit=200_000_000)
    print("arranque:", out.strip().splitlines()[-1])
    assert lcd.madctl == 0x00, f"MADCTL {lcd.madctl}"
    # que pinte la primera pantalla entera y siga viva un rato
    done = 0
    while lcd.pixels < 240 * 320 and done < 3_000_000_000:
        try: m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=2_000_000)
        except emu.UcError as e: raise m.fault or Violation(f"{e} en {m.u.reg_read(emu.A.UC_ARM_REG_PC):08X}")
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC); done += 2_000_000
    assert lcd.pixels >= 240 * 320, f"solo {lcd.pixels} puntos enviados"
    for _ in range(50):
        m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=2_000_000)
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC)
    ebss, estack = sym["_ebss"], 0x2000BFF8
    ram = m.u.mem_read(ebss, estack - ebss)
    free = 0
    while free + 4 <= len(ram) and struct.unpack_from("<I", ram, free)[0] == STACK_MARK: free += 4
    print(f"pila: {estack - ebss} bytes, sin tocar {free} (usados como mucho {estack - ebss - free})")
    assert free >= 1024, "menos de 1 KB de margen en la pila"
    bk = [w for w in m.bka.writes if w[0] == 0x38]
    print(f"pantalla: {lcd.pixels} puntos enviados; BK4819 A sintonizado {len(bk)} veces")
    if len(sys.argv) > 2: lcd.ppm(sys.argv[2]); print("pantalla guardada en", sys.argv[2])
    print("emulación de la emisora: todo correcto")


if __name__ == "__main__":
    main()
