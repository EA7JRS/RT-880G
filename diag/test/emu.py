#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Ejecuta el .bin REAL en un Cortex-M4 emulado (Unicorn) con chips simulados y vigila
los cables: si alguna orden pudiera transmitir, borrar o escribir, la prueba falla.
Las reglas de aquí están escritas aparte de src/policy.c a propósito.
Uso: emu.py imagen.bin   (busca al lado diag.elf para los símbolos)"""
import math, os, random, re, struct, subprocess, sys, zlib
from unicorn import Uc, UcError, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_INVALID, UC_HOOK_CODE
from unicorn import arm_const as A

BASE, END = 0x08002800, 0x08040000
A_, B_, C_, D_, F_ = 0, 1, 2, 3, 5
MODE_IN, MODE_OUT, MODE_AF, MODE_AN = range(4)


class Violation(Exception):
    pass


class BK:
    """BK4819: registro + dato por el flanco de subida; lectura desde el flanco de bajada."""
    def __init__(s, m, name, cs, sck, sda, present=True):
        s.m, s.name, s.cs, s.sck, s.sda, s.present = m, name, cs, sck, sda, present
        s.reg = {0x30: 0xC1FE, 0x33: 0x000C, 0x36: 0x00FF, 0x37: 0x1D0F, 0x38: 0x1234}  # como si viniera transmitiendo
        s.reg[0x67] = 100
        s.n = 0; s.sh = 0; s.out = None; s.writes = []; s.off_at = None

    def edge(s, pin, v):
        if not s.present:
            return
        if pin == s.cs:
            s.n = 0; s.sh = 0; s.out = None
        elif pin == s.sck and not s.m.level(s.cs):
            if v:
                if s.out is not None:
                    if s.m.mode(s.sda) == MODE_OUT:
                        raise Violation(f"{s.name}: el MCU y el chip manejan SDA a la vez")
                    return
                s.sh = (s.sh << 1) | s.m.level(s.sda); s.n += 1
                if s.n == 24:
                    s.write(s.sh >> 16, s.sh & 0xFFFF)
                elif s.n > 24:
                    raise Violation(f"{s.name}: trama de más de 24 bits")
            else:
                if s.out is None and s.n == 8 and s.sh & 0x80:
                    leido = s.reg.get(s.sh & 0x7F, 0)
                    if s.sh & 0x7F == 0x7E: leido |= 0x07C0     # como el chip de verdad: se escribe B02E y se lee B7EE (radio de Manuel, 2027-01-01)
                    s.out = [(leido >> i) & 1 for i in range(15, -1, -1)]
                elif s.out:
                    s.out.pop(0)

    def drives(s, pin):
        if s.present and pin == s.sda and s.out and not s.m.level(s.cs):
            return s.out[0]

    def write(s, reg, val):
        s.writes.append((reg, val))
        if reg & 0x80:
            raise Violation(f"{s.name}: escritura con bit de lectura")
        if reg == 0x30 and val & 0x0E: raise Violation(f"{s.name}: 0x30={val:04X} activa PA, micro o TX")
        if reg == 0x33 and val & 0x0C: raise Violation(f"{s.name}: 0x33={val:04X} da tensión a TX")
        if reg == 0x36 and val & 0xFF80: raise Violation(f"{s.name}: 0x36={val:04X} habilita el PA")
        if reg in (0x40, 0x50, 0x58, 0x5A, 0x5F, 0x72) or (reg in (0x70, 0x71, 0x51) and val):
            raise Violation(f"{s.name}: 0x{reg:02X}={val:04X} es de transmisión")
        if s.name == "B" and reg == 0x33 and val: raise Violation("B: 0x33 distinto de 0")
        if reg == 0 and val & 0x8000:
            s.reg = {k: 0 for k in range(128)}
            s.reg[0x67] = 100; s.reg[0x33] = 0x000C  # valor feo tras el reset: el firmware debe cerrarlo
        s.reg[reg] = val
        r = s.reg
        if s.off_at is None and not r[0x30] and not r[0x33] and r[0x36] == 0x7F:
            s.off_at = s.m.cyc


class CMX:
    def __init__(s, m, present=True): s.m, s.present = m, present; s.n = s.sh = 0; s.out = None; s.log = []; s.touched = False
    CS, CLK, TXD, RXD = (F_, 1), (A_, 1), (A_, 0), (A_, 2)

    def edge(s, pin, v):
        if pin == s.CS:
            if not v: s.touched = True
            elif s.n in (8, 24) and s.out is None: s.frame()
            elif s.n and s.out is None: raise Violation(f"CMX: trama de {s.n} bits")
            s.n = s.sh = 0; s.out = None
        elif pin == s.CLK and not s.m.level(s.CS):
            if v:
                if s.out is not None: return
                s.sh = s.sh << 1 | s.m.level(s.TXD); s.n += 1
            elif s.n == 8 and s.sh == 0xE6 and s.out is None:
                s.out = [(0x2400 >> i) & 1 for i in range(15, -1, -1)]
            elif s.out: s.out.pop(0)

    def drives(s, pin):
        if s.present and pin == s.RXD and s.out and not s.m.level(s.CS): return s.out[0]

    def frame(s):
        reg, val = (s.sh, None) if s.n == 8 else (s.sh >> 16, s.sh & 0xFFFF)
        s.log.append((reg, val))
        if reg == 0xE1 and val: raise Violation(f"CMX: modo TX {val:04X}")
        if reg not in (0x01, 0xE0, 0xE1, 0xE2): raise Violation(f"CMX: registro {reg:02X}")


class NOR:
    CS, SCK, DO, DI = (B_, 12), (B_, 13), (B_, 14), (B_, 15)

    def __init__(s, m, present=True):
        s.m, s.present = m, present
        s.mem = bytes([0x9A]) + random.Random(1).randbytes(8191); s.start()

    def start(s): s.n = 0; s.sh = 0; s.cmd = None; s.addr = 0; s.bit = 1

    def edge(s, pin, v):
        if pin == s.CS: s.start()
        elif pin == s.SCK and not s.m.level(s.CS):
            if v:
                s.sh = (s.sh << 1 | s.m.level(s.DI)) & 0xFFFFFFFF; s.n += 1
                if s.n == 8:
                    s.cmd = s.sh & 0xFF
                    if s.cmd not in (0x03, 0x05, 0x15, 0x35, 0x48, 0x9F, 0xAB): raise Violation(f"flash externa: orden {s.cmd:02X}")
                if s.n == 32: s.addr = s.sh & 0xFFFFFF
            else:
                k = None
                if s.cmd == 0x9F and s.n >= 8: k = s.n - 8; data = b"\x85\x60\x16"
                elif s.cmd in (0x05, 0x15, 0x35) and s.n >= 8: k = s.n - 8; data = {0x05: b"\0", 0x15: b"\x20", 0x35: b"\x02"}[s.cmd]
                elif s.cmd == 0x48 and s.n >= 40:
                    if s.addr not in (0x1000, 0x2000, 0x3000): raise Violation(f"zona segura {s.addr:06X}")
                    k = s.n - 40; data = b"\xFF"
                elif s.cmd == 0x03 and s.n >= 32: k = s.n - 32; data = None
                if k is not None:
                    i = k >> 3
                    b = data[i % len(data)] if data else (s.mem[s.addr + i] if s.addr + i < len(s.mem) else 0xFF)
                    s.bit = b >> (7 - (k & 7)) & 1

    def drives(s, pin):
        if s.present and pin == s.DO and not s.m.level(s.CS): return s.bit


class SI:
    """Esclavo I2C mínimo en 0x11."""
    SCL, SDA, PWR = (C_, 0), (C_, 1), (C_, 5)

    def __init__(s, m, present=True): s.m, s.present = m, present; s.st = "idle"; s.low = False; s.rx = []; s.n = s.sh = 0; s.out = []; s.cmds = []; s.rds = []

    def edge(s, pin, v):
        if not s.present or not s.m.level(s.PWR) or pin not in (s.SCL, s.SDA): return
        scl = s.m.level(s.SCL)
        if pin == s.SDA and scl:
            if not v: s.st = "addr"; s.n = s.sh = 0; s.low = False; s.rx = []
            else:
                if s.st == "wr": s.cmds.append(bytes(s.rx))
                s.st = "idle"; s.low = False
            return
        if pin != s.SCL: return
        if v:
            if s.st in ("addr", "wr") and s.n < 8: s.sh = s.sh << 1 | s.m.level(s.SDA)
            if s.st == "rd" and s.n == 8 and s.m.level(s.SDA): s.st = "end"
            s.n += 1
        else:
            if s.st in ("addr", "wr"):
                if s.n == 8:
                    if s.st == "addr":
                        s.dir = s.sh & 1
                        if s.sh >> 1 != 0x11: s.st = "idle"; return
                    else: s.rx.append(s.sh)
                    s.low = True
                elif s.n == 9:
                    s.low = False; s.n = s.sh = 0
                    if s.st == "addr":
                        s.st = "rd" if s.dir else "wr"
                        if s.dir and s.cmds and s.cmds[-1][:1] == b"\x24":       # FM_RDS_STATUS: un grupo de la cola (A, B, C, D, errores)
                            if len(s.cmds[-1]) > 1 and s.cmds[-1][1] & 2: s.rds.clear()
                            n = len(s.rds); g = s.rds.pop(0) if n else (0, 0, 0, 0, 0)
                            s.out = [0x80, 1, 1, min(n, 25), *(b for w in g[:4] for b in (w >> 8, w & 255)), g[4]]; s.load()
                        elif s.dir: s.out = [0x81 if s.cmds and s.cmds[-1][:1] == b"\x14" else 0x80, 32, ord("1"), ord("0"), 0, 0, 0x41, 11]; s.load()      # tras GET_INT_STATUS, STC
            elif s.st == "rd":
                if s.n == 9: s.n = 0; s.load()
                elif s.n == 8: s.low = False
                else: s.low = not (s.cur >> (7 - s.n) & 1)
            elif s.st == "end": s.low = False

    def load(s): s.cur = s.out.pop(0) if s.out else 0xFF; s.low = not (s.cur >> 7 & 1)

    def drives(s, pin):
        if s.present and pin == s.SDA and s.low: return 0


class Machine:
    def __init__(s, image, sym, skip_lcd=True, absent=(), pb4=0, gps=True, tone=1000, dirty=False, step=400):
        s.sym, s.cyc, s.step, s.pb4, s.gps, s.tone = sym, 0, step, pb4, gps, tone
        s.out = bytearray(); s.rxq = bytearray(); s.regs = {}; s.fault = None; s.gate_time = None
        s.gpio = {p: {"mode": 0, "od": 0, "pull": 0, "odt": 0} for p in range(6)}
        s.dirty = dirty
        if dirty:                                     # como si el arranque anterior dejara TX abierta
            s.gpio[C_].update(mode=1 << 30, odt=1 << 15); s.gpio[B_].update(mode=1 << 22, odt=1 << 11)
        s.bka = BK(s, "A", (A_, 8), (F_, 6), (C_, 9), "bk" not in absent)
        s.bkb = BK(s, "B", (C_, 7), (C_, 8), (C_, 6), "bk" not in absent)
        s.cmx, s.nor, s.si = CMX(s, "cmx" not in absent), NOR(s, "nor" not in absent), SI(s, "si" not in absent)
        s.chips = [s.bka, s.bkb, s.cmx, s.nor, s.si]
        s.adc_ch = 0; s.adc_cr2 = 0; s.adc_seen = 0; s.crm_cfg = 0x1000000A & ~0; s.buttons = {}
        s.gps_i = 0; s.gps_t = 0
        s.nmea = s.make_nmea()
        u = s.u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        u.ctl_set_cpu_model(A.UC_CPU_ARM_CORTEX_M4)
        u.mem_map(0x08000000, 0x40000); u.mem_map(0x20000000, 0xC000)
        u.mem_write(BASE, image)
        if skip_lcd: u.mem_write(sym["lcd_test"], b"\x70\x47")
        u.mem_write(0x20000000, random.Random(7).randbytes(0xC000))
        for base, size in ((0x40000000, 0x24000), (0xE0000000, 0x100000), (0x1FFFF000, 0x1000)):
            u.mmio_map(base, size, s.rd, base, s.wr, base)
        u.hook_add(UC_HOOK_MEM_INVALID, s.bad)
        s.sp, s.pc = struct.unpack("<II", image[:8])
        assert s.sp == 0x2000BFF8 and s.pc & 1 and BASE <= s.pc < END, "vector de arranque"
        u.reg_write(A.UC_ARM_REG_SP, s.sp)

    @staticmethod
    def make_nmea():
        t = b""
        for b in ("GNGGA,101010.00,3600.0000,N,00600.0000,W,1,09,1.0,10.0,M,50.0,M,,", "GPGSV,3,1,11,01,40,083,46",
                  "BDGSV,1,1,04,01,40,083,46", "GPTXT,01,01,01,ANTENNA OK"):
            x = 0
            for c in b.encode(): x ^= c
            t += b"$%s*%02X\r\n" % (b.encode(), x)
        return t

    # --- pines ---
    def mode(s, pin): return s.gpio[pin[0]]["mode"] >> (2 * pin[1]) & 3

    def level(s, pin):
        g = s.gpio[pin[0]]; n = pin[1]
        ext = None
        for c in s.chips:
            d = c.drives(pin)
            if d is not None: ext = d
        if s.mode(pin) == MODE_OUT:
            v = g["odt"] >> n & 1
            if g["od"] >> n & 1 and v: return ext if ext is not None else 1
            return v
        if ext is not None: return ext
        if pin == (B_, 4) and s.pb4 is not None: return s.pb4
        if pin in s.buttons: return s.buttons[pin]()
        return {1: 1, 2: 0}.get(g["pull"] >> (2 * n) & 3, 0)

    def set_gpio(s, port, key, val):
        g = s.gpio[port]; old = [s.quick(port, n) for n in range(16)]
        g[key] = val
        s.check()
        for n in range(16):
            v = s.quick(port, n)
            if v != old[n]:
                for c in s.chips: c.edge((port, n), v)

    def quick(s, port, n):
        g = s.gpio[port]
        if g["mode"] >> (2 * n) & 3 != MODE_OUT: return None if port not in (C_,) or n != 1 else 1
        return g["odt"] >> n & 1

    def check(s):
        """Se cumple desde que las puertas se cierran por primera vez, y ya para siempre."""
        c, b = s.gpio[C_], s.gpio[B_]
        out = lambda g, n: g["mode"] >> (2 * n) & 3 == MODE_OUT
        closed = out(c, 15) and not c["odt"] >> 15 & 1 and out(b, 11) and not b["odt"] >> 11 & 1 \
            and out(b, 7) and b["odt"] >> 7 & 1 and out(c, 3) and not c["odt"] >> 3 & 1
        if closed and s.gate_time is None: s.gate_time = True
        elif s.gate_time and not closed: raise Violation("una puerta de transmisión se ha abierto")

    # --- MMIO ---
    def guard(f):
        def g(s, *a):
            try: return f(s, *a)
            except Exception as e:                    # Unicorn se traga las excepciones de los hooks
                if s.fault is None: s.fault = e
                s.u.emu_stop(); return 0
        return g

    @guard
    def rd(s, u, off, size, base):
        a = base + off
        if a == 0xE0001004: s.cyc += s.step; return s.cyc & 0xFFFFFFFF
        if 0x40020000 <= a < 0x40021800:
            p, r = (a - 0x40020000) >> 10, a & 0x3FF
            g = s.gpio[p]
            if r == 0x10: return sum(s.level((p, n)) << n for n in s.wanted(p))
            return {0: g["mode"], 4: g["od"], 0xC: g["pull"], 0x14: g["odt"]}.get(r, s.regs.get(a, 0))
        if a == 0x40023800: return s.regs.get(a, 0) | 2
        if a == 0x40023808:
            v = s.regs.get(a, 0x0000100A); return v & ~0xC | (v & 3) << 2
        if a == 0x40011400: return 0x80 | (0x20 if s.rxq else 0)
        if a == 0x40011404: return s.rxq.pop(0) if s.rxq else 0
        if a == 0x40004400: return 0x20 if s.gps_ready() else 0
        if a == 0x40004404:
            s.gps_t = s.cyc + 8000; s.gps_i += 1; return s.nmea[(s.gps_i - 1) % len(s.nmea)]
        if a == 0x40012000: return 0x42
        if a == 0x40012008: return s.adc_cr2 & 1
        if a == 0x4001204C:
            if s.adc_ch == 5: return int(2048 + 600 * math.sin(2 * math.pi * s.tone * s.cyc / 8e6))
            return {7: 2300, 12: 4000, **getattr(s, "adc_fijo", {})}.get(s.adc_ch, 0)
        if a == 0xE0042000: return 0x700A3243
        if a == 0x1FFFF7E0: return 256
        return s.regs.get(a, 0)

    WANTED = {A_: (2,), B_: (4, 6, 14), C_: (0, 1, 6, 9, 10, 11, 12), D_: (2,), F_: ()}
    def wanted(s, p): return s.WANTED.get(p, ())

    def gps_ready(s):
        ok = s.gps and s.level((B_, 9)) and s.regs.get(0x40004408) == 833 and s.regs.get(0x4000440C, 0) & 0x2004 == 0x2004
        return ok and s.cyc >= s.gps_t

    ALLOWED = [(0x40023800, 0x400238A8), (0x40003000, 0x4000300C), (0x40004400, 0x40004418), (0x40011400, 0x40011418),
               (0x40012000, 0x400120D4), (0x40012304, 0x40012308), (0xE000E010, 0xE000EE00), (0xE0001000, 0xE0001004)]

    @guard
    def wr(s, u, off, size, val, base):
        a = base + off
        if 0x40020000 <= a < 0x40021800:
            p, r = (a - 0x40020000) >> 10, a & 0x3FF
            if   r == 0x18: s.set_gpio(p, "odt", s.gpio[p]["odt"] | val)
            elif r == 0x28: s.set_gpio(p, "odt", s.gpio[p]["odt"] & ~val)
            elif r in (0, 4, 0xC): s.set_gpio(p, {0: "mode", 4: "od", 0xC: "pull"}[r], val)
            elif r in (8, 0x20, 0x24): s.regs[a] = val
            else: raise Violation(f"escritura GPIO {a:08X}")
            return
        if not any(lo <= a < hi for lo, hi in s.ALLOWED):
            raise Violation(f"escritura en {a:08X}, fuera de lo previsto")
        if not s.gate_time and a not in (0x40023830, 0xE000ED08):
            raise Violation(f"escritura en {a:08X} antes de cerrar las puertas de transmisión")
        s.regs[a] = val
        if a == 0x40011404: s.out.append(val & 0xFF)
        if a == 0x40012034: s.adc_ch = val & 31
        if a == 0x40012008: s.adc_cr2 = val

    def bad(s, u, access, addr, size, val, _):
        s.fault = s.fault or Violation(f"acceso no válido a {addr:08X} desde {u.reg_read(A.UC_ARM_REG_PC):08X}")
        return False

    # --- ejecución ---
    def run(s, until, limit=400_000_000, pc=None):
        """Sigue hasta que la salida contenga `until`."""
        start = len(s.out); done = 0
        pc = pc or getattr(s, "at", s.pc)
        while done < limit:
            try: s.u.emu_start(pc | 1, 0xFFFFFFFF, count=200_000)
            except UcError as e: raise s.fault or Violation(f"{e} en {s.u.reg_read(A.UC_ARM_REG_PC):08X}")
            if s.fault: raise s.fault
            pc = s.at = s.u.reg_read(A.UC_ARM_REG_PC); done += 200_000
            if until in s.out[start:]: return s.out[start:].decode("ascii", "replace")
        raise Violation(f"no llega a {until!r}; última salida: {bytes(s.out[-200:])!r}")

    def order(s, text, until=b"LISTO\r\n", **k): s.rxq += text + b"\n"; return s.run(until, **k)


def values(t): return dict(l.split("=", 1) for l in t.splitlines() if "=" in l)


def expect(got, **want):
    for k, v in want.items():
        assert got.get(k) == v, f"{k}: esperado {v!r}, obtenido {got.get(k)!r}"


def main():
    path = sys.argv[1]
    image = open(path, "rb").read()
    assert len(image) == 246 * 1024, "tamaño de la imagen"
    elf = os.path.join(os.path.dirname(path), "diag.elf")
    nm = subprocess.run(["arm-none-eabi-nm", elf], capture_output=True, text=True, check=True).stdout
    sym = {n: int(a, 16) & ~1 for a, _, n in re.findall(r"^(\w+) (\w) (\w+)$", nm, re.M)}
    ok = lambda m: print("  bien:", m)

    m = Machine(image, sym, dirty=True, step=0)
    # Aquí importa el tiempo: se cuentan 2 ciclos por instrucción, estimación prudente a 8 MHz
    hook = m.u.hook_add(UC_HOOK_CODE, lambda *_: setattr(m, "cyc", m.cyc + 2))
    m.run(b"INICIO"); m.u.hook_del(hook); m.step = 400
    m.run(b"LISTO\r\n"); v = values(m.out.decode())
    expect(v, bk_a_presente="si", bk_b_presente="si", bk_a_apagado="si", bk_b_apagado="si", pb4="bajo", modem="CMX868",
           si4732="si", si4732_pn="32", si4732_fw="1.0", flash_id="856016", flash_estado="000220", flash_zona_segura="vacia", calibracion="marca_9A", adc="si",
           bateria_adc="2300", lateral="ninguna", ptt="suelta", gps="si", gps_baudios="9600", gps_a_la_vista="11",
           gps_usados="9", gps_calidad="1", gps_antena="OK", bloqueos="0", reloj_8mhz="si", pantalla="barras_enviadas",
           calibracion_crc32="%08X" % zlib.crc32(m.nor.mem[:4096]))
    assert m.si.cmds[0] == b"\x01\x1F\x05", m.si.cmds
    assert "3600" not in m.out.decode() and "00600" not in m.out.decode(), "coordenadas en el informe"
    assert m.bka.off_at < 8_000_000 // 50 and m.bkb.off_at < 8_000_000 // 50, "apagado de RF tardío"
    assert m.gpio[F_]["odt"] >> 8 & 1 == 0, "altavoz encendido sin pedirlo"
    ok(f"informe completo; RF apagada en unos {max(m.bka.off_at, m.bkb.off_at) / 8000:.0f} ms aunque arranque transmitiendo")

    for hz, r33, relay in ((145500000, 0x10, 0), (433500000, 0x20, 0), (28500000, 0x01, 1), (1090000000, 0x02, 1)):
        expect(values(m.order(b"F%d" % hz)), recepcion="si", rx_hz=str(hz), rssi_dBm_sin_calibrar="-110")
        r = m.bka.reg
        assert (r[0x39] << 16 | r[0x38]) * 10 == hz and r[0x33] == r33 and m.level((F_, 0)) == relay and r[0x30] == 0xBFF1
    m.order(b"A1"); assert m.level((F_, 8)) == 1
    m.order(b"Z0"); assert m.bka.reg[0x47] == 0x6040
    assert m.bka.reg[0x2B] == 0xC000
    expect(values(m.order(b"N1")), audio="plano", audio_2B_antes="C000"); assert m.bka.reg[0x2B] == 0xC700
    expect(values(m.order(b"N0")), audio="normal", audio_2B_antes="C700"); assert m.bka.reg[0x2B] == 0xC000
    m.order(b"N1"); m.order(b"F145500000"); assert m.bka.reg[0x2B] == 0xC000, "sintonizar no repone el audio normal"
    m.order(b"X"); assert m.level((F_, 8)) == 0 and m.bka.reg[0x30] == 0
    for bad in (b"F", b"F0", b"F99999999999", b"F700000000", b"F145.5", b"A2", b"N1", b"N2", b"P3", b"I1", b"x" * 40, b"\x39\x33\x05\x10\xD3"):
        assert "error=" in m.order(bad), bad
    ok("recepción en las cuatro rutas y órdenes erróneas rechazadas")

    m.step = 40
    text = m.order(b"P0"); v = values(text); m.step = 400
    raw = [int(x, 16) for l in text.splitlines() if l.startswith("pa5:") for x in re.findall("...", l.split(":")[2])]
    assert len(raw) == 2048 and zlib.crc32(struct.pack("<2048H", *raw)) == int(v["pa5_crc32"], 16)
    assert 4200 < int(v["pa5_rms_x10"]) < 4300 and int(v["pa5_retraso_max_us"]) < 20, v
    open(os.path.join(os.path.dirname(path), "pa5.txt"), "w").write(text)
    ok("captura de PA5: 2048 muestras, suma y nivel correctos")

    m.buttons[(B_, 6)] = lambda: 0
    m.buttons[(C_, 11)] = lambda: 0 if not m.gpio[B_]["odt"] >> 2 & 1 else 1          # columna 1, fila 1 = «5»
    m.rxq += b"K\n"
    t = m.run(b"tecla=5"); m.rxq += b"q"; t += m.run(b"LISTO\r\n")
    assert "pulsada (no transmite)" in t
    m.buttons.clear()
    m.rxq += b"H\n"; m.run(b"minutos"); m.rxq += b"q"; assert "cancelado" in m.run(b"LISTO\r\n")
    m.order(b"D")
    ok("teclas, PTT sin efecto, volcado de registros y cancelación")

    m = Machine(image, sym, pb4=1); v = values(m.run(b"LISTO\r\n"))
    expect(v, pb4="alto", modem="otro_modem"); assert not m.cmx.touched, "se han movido las líneas del otro módem"
    ok("con PB4 alto no se toca el módem desconocido")

    m = Machine(image, sym, absent=("bk", "cmx", "nor", "si"), gps=False); v = values(m.run(b"LISTO\r\n"))
    expect(v, bk_a_presente="NO", bk_b_presente="NO", bk_a_apagado="NO", modem="no_responde", si4732="no_responde",
           flash_id="FFFFFF", gps="NO")
    assert "recepcion=NO" in m.order(b"F145500000")
    m = Machine(image, sym, pb4=None, gps=False); expect(values(m.run(b"LISTO\r\n")), pb4="al_aire", modem="sin_probar")
    ok("sin ningún chip termina igual y lo dice")

    rnd = random.Random(880)
    m = Machine(image, sym, gps=False); m.run(b"LISTO\r\n")

    for i in range(300):
        k = rnd.random()
        if k < .5: c = bytes([rnd.choice(b"FASXZPD?IL")]) + str(rnd.choice([0, 1, 2, rnd.randrange(2**33)])).encode() * rnd.randrange(2)
        else: c = bytes(x for x in rnd.randbytes(rnd.randrange(1, 24)) if x not in (10, 13, ord("H"), ord("K"))) or b"?"
        m.order(c)
    assert values(m.order(b"I"))["bloqueos"] == "0"
    ok("300 órdenes al azar: ninguna escritura de transmisión")

    m.fault = None
    t = m.run(b"\r\nFALLO", pc=sym["Fault_Handler"], limit=5_000_000)
    ok("un fallo cierra las puertas y avisa")

    m = Machine(image, sym, skip_lcd=False, gps=False)
    pix = m.run(b"barras_enviadas", limit=2_000_000_000)
    assert m.level((A_, 4)) == 1
    ok("la prueba de pantalla termina y enciende la luz")
    print("emulación: todo correcto")


if __name__ == "__main__":
    main()
