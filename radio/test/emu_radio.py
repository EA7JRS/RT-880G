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
from emu import A_, B_, C_, F_, Machine, Violation

STACK_MARK = 0x880DA7A5


class Radio(Machine):
    """La máquina del diagnóstico, más el PLL y las esperas de la flash que pone radio/src/reloj.c (120 MHz)."""
    ALLOWED = Machine.ALLOWED + [(0x40023C00, 0x40023C04)]

    def __init__(s, *a, **k):
        super().__init__(*a, **k)
        s.psr = 0x150

    @emu.Machine.guard
    def rd(s, u, off, size, base):
        a = base + off
        if a == 0x40023800:                       # CRM_CTRL: HICK estable, y el PLL estable si está encendido
            v = s.regs.get(a, 0) | 2
            return v | (1 << 25) if v & (1 << 24) else v & ~(1 << 25)
        if a == 0x40023C00: return s.psr
        return super().rd(u, off, size, base)

    @emu.Machine.guard
    def wr(s, u, off, size, val, base):
        if base + off == 0x40023C00:
            s.psr = val
            if s.regs.get(0x40023808, 0) & 3 == 2 and (val & 7) < 3:
                raise Violation("esperas de la flash bajadas con el PLL a 120 MHz")
            return
        if base + off == 0x40023808 and val & 3 == 2 and (s.psr & 7) < 3:
            raise Violation("el PLL entra sin 3 ciclos de espera en la flash")
        if base + off == 0x40023804 and val & 0x7FC7 and (val >> 6 & 0x1FF) * 8 // max(val & 15, 1) // (1 << (val >> 16 & 7)) // 2 > 120:
            raise Violation(f"PLL por encima de 120 MHz con la LDO en 1,2 V (PLLCFG {val:08X})")
        return super().wr(u, off, size, val, base)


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
    m = Radio(image, sym, skip_lcd=False, step=6000)      # 120 MHz: 15 veces más ciclos por lectura del reloj
    lcd = LCD(m); m.chips.append(lcd)
    # Hasta la primera pantalla: en la radio va a 8 MHz y el perro guardián salta a los ~6 s sin alimentarlo. Con más
    # de 30 millones de instrucciones antes de pintar, la pantalla se quedaba negra (2026-12-29)
    primera = {}
    m.u.hook_add(emu.UC_HOOK_CODE, lambda u, a, sz, _: primera.setdefault("n", hechas[0]), begin=sym["refrescar"], end=sym["refrescar"])
    hechas = [0]
    pc = m.pc
    while "n" not in primera and hechas[0] < 200_000_000:
        m.u.emu_start(pc | 1, 0xFFFFFFFF, count=500_000)
        if m.fault: raise m.fault
        pc = m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC); hechas[0] += 500_000
    assert "n" in primera, "no llega a pintar"
    print(f"hasta la primera pantalla: {primera['n'] / 1e6:.1f} millones de instrucciones (~{primera['n'] / 120e6:.2f} s a 120 MHz)")
    assert primera["n"] < 30_000_000, "tarda demasiado en pintar: a 8 MHz, si el PLL no arranca, el perro guardián reiniciaría la radio"
    out = bytes(m.out).decode("ascii", "replace")
    assert "solo recepcion" in out, out
    assert "reloj 120 MHz" in out, out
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
    # Una tecla mantenida mientras se pinta: ARRIBA = columna 3 (PB0), fila 1 (PC11). Con el teclado leído solo en el
    # bucle, a 8 MHz se perdía (2026-12-29); ahora se lee también entre franjas y ha de llegar a mando_tecla()
    teclas = []
    m.u.hook_add(emu.UC_HOOK_CODE, lambda u, a, sz, _: teclas.append(1), begin=sym["mando_tecla"], end=sym["mando_tecla"])
    m.buttons[(C_, 11)] = lambda: 0 if not m.gpio[B_]["odt"] & 1 else 1
    van = 0
    while not teclas and van < 120_000_000:
        m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=500_000)
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC); van += 500_000
    m.buttons.clear()
    assert teclas, "la tecla ARRIBA no llega a mando_tecla()"
    print(f"tecla ARRIBA: llega a mando_tecla() tras {van / 1e6:.1f} millones de instrucciones")
    for _ in range(20):
        m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=2_000_000)
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC)
    # Lateral inferior (ADC ~1312): abre la radio FM comercial; el SI4732 ha de encenderse en FM, sintonizar 98 MHz y
    # el audio pasar a él (PC4 alto). Luego se suelta
    m.adc_fijo = {12: 1312}
    for _ in range(5):        # unos 270 ms: pulsación corta
        m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=2_000_000)
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC)
    m.adc_fijo = {}
    van = 0
    while not any(c[:1] == b"\x20" for c in m.si.cmds) and van < 400_000_000:
        m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=2_000_000)
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC); van += 2_000_000
    assert bytes([0x01, 0x10, 0x05]) in m.si.cmds, f"el SI4732 no se enciende en FM: {m.si.cmds[:4]}"
    sint = [c for c in m.si.cmds if c[:1] == b"\x20"]
    assert sint and sint[0][2:4] == bytes([0x26, 0x48]), f"no sintoniza 98 MHz: {sint[:2]}"
    assert m.gpio[C_]["odt"] >> 4 & 1, "el audio no pasa al SI4732 (PC4)"
    assert bytes([0x80, 0x02]) in m.si.cmds and bytes([0x81, 0x02]) in m.si.cmds, "GPO1 del SI4732 sin poner en alto, como fábrica"
    print(f"radio FM comercial: SI4732 encendido y en 98,0 MHz tras {van / 1e6:.0f} millones de instrucciones")
    ebss, estack = sym["_ebss"], 0x2000BFF8
    ram = m.u.mem_read(ebss, estack - ebss)
    free = 0
    while free + 4 <= len(ram) and struct.unpack_from("<I", ram, free)[0] == STACK_MARK: free += 4
    print(f"pila: {estack - ebss} bytes, sin tocar {free} (usados como mucho {estack - ebss - free})")
    assert free >= 1024, "menos de 1 KB de margen en la pila"
    bk = [w for w in m.bka.writes if w[0] == 0x38]
    assert m.mode((F_, 8)) == 1, "PF8 (amplificador de audio) no es salida: el altavoz no puede sonar"
    print(f"pantalla: {lcd.pixels} puntos enviados; BK4819 A sintonizado {len(bk)} veces")
    if len(sys.argv) > 2: lcd.ppm(sys.argv[2]); print("pantalla guardada en", sys.argv[2])
    print("emulación de la emisora: todo correcto")


if __name__ == "__main__":
    main()
