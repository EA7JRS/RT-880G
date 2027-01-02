#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Arranca la emisora REAL (build/rt880g-radio.bin) en el Cortex-M4 emulado del diagnóstico (diag/test/emu.py), con los
mismos chips simulados y las mismas reglas: ninguna orden puede transmitir ni escribir la flash. Además lee la
pantalla por el SPI de software y la guarda en PPM, y mide la pila que queda.
Uso: emu_radio.py build/rt880g-radio.bin [pantalla.ppm]"""
import random
import math, os, re, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "diag", "test"))
import emu
from emu import A_, B_, C_, F_, Machine, Violation

STACK_MARK = 0x880DA7A5


class NORW(emu.NOR):
    """La W25Q32JV de la RT-880G de Manuel (EF 40 16), con escritura: solo en nuestras dos zonas, el registro 1 solo en
    volátil (50 y 01) y con la protección por bloques de la hoja. Nada se graba ni se borra sin la calibración protegida
    (0x68), salvo lo que la propia protección bloquea. El resto, como la del diagnóstico."""
    ZONAS = ((0x0E0000, 0x100000), (0x3E0000, 0x400000))

    def __init__(s, m, mem=None):
        s.m, s.present = m, True
        if mem is None:
            mem = bytearray(b"\xFF") * 0x400000; mem[0:8192] = bytes([0x9A]) + emu.random.Random(1).randbytes(8191)
        s.mem = mem; s.cal = bytes(mem[:0x3E0000]); s.sr1 = 0; s.wel = s.vwel = 0; s.ultima = None
        s.datos = bytearray(); s.grabados = s.borrados = s.bloqueados = 0; s.start()

    def protegida(s, d):
        b, tb, sec = s.sr1 >> 2 & 7, s.sr1 >> 5 & 1, s.sr1 >> 6 & 1
        if not b: return False
        n = 4096 << min(b - 1, 3) if sec else (0x400000 if b == 7 else 65536 << (b - 1))
        return d < n if tb else d >= 0x400000 - n

    def suelta(s):
        """CS arriba: la orden se ejecuta si está entera"""
        c, n, ant = s.cmd, s.n, s.ultima
        s.ultima = c if n >= 8 else None
        if c is None or n < 8: return
        if c == 0x06: s.wel = 1; return
        if c == 0x50: s.vwel = 1; return
        if c == 0x01:
            if not (ant == 0x50 and s.vwel): raise Violation("registro 1 de la flash escrito de forma permanente")
            if n != 16: raise Violation(f"registro 1 con {n} bits")
            v = s.dato & 0xFC
            if v not in (0x00, 0x44, 0x68): raise Violation(f"registro 1 = {v:02X}")
            s.sr1 = v; s.vwel = 0; return
        s.vwel = 0
        if c in (0x02, 0x20) and n >= 32 and s.wel:
            s.wel = 0; a = s.addr
            if not any(lo <= a < hi for lo, hi in s.ZONAS): raise Violation(f"flash: {c:02X} en {a:06X}, fuera de nuestras zonas")
            if s.protegida(a): s.bloqueados += 1; return
            if s.sr1 != 0x68: raise Violation(f"flash: {c:02X} en {a:06X} con la calibración sin proteger (registro 1 = {s.sr1:02X})")
            if c == 0x20 and n == 32: base = a & ~4095; s.mem[base:base + 4096] = b"\xFF" * 4096; s.borrados += 1
            if c == 0x02 and n > 32:
                for i, v in enumerate(s.datos): d = (a & ~255) | ((a + i) & 255); s.mem[d] &= v
                s.grabados += 1

    def edge(s, pin, v):
        if pin == s.CS:
            if v: s.suelta()
            s.start(); s.datos = bytearray(); return
        if pin == s.SCK and not s.m.level(s.CS):
            if v:
                s.sh = (s.sh << 1 | s.m.level(s.DI)) & 0xFFFFFFFF; s.n += 1
                if s.n == 8:
                    s.cmd = s.sh & 0xFF
                    if s.cmd not in (0x01, 0x02, 0x03, 0x05, 0x06, 0x15, 0x20, 0x35, 0x48, 0x50, 0x9F, 0xAB): raise Violation(f"flash externa: orden {s.cmd:02X}")
                if s.n == 16 and s.cmd == 0x01: s.dato = s.sh & 0xFF
                if s.n == 32: s.addr = s.sh & 0xFFFFFF
                if s.cmd == 0x02 and s.n > 32 and s.n % 8 == 0: s.datos.append(s.sh & 0xFF)
            else:
                k = None; data = None
                if s.cmd == 0x9F and s.n >= 8: k = s.n - 8; data = b"\xEF\x40\x16"
                elif s.cmd in (0x05, 0x15, 0x35) and s.n >= 8: k = s.n - 8; data = {0x05: bytes([s.sr1 | s.wel << 1]), 0x15: b"\x60", 0x35: b"\x02"}[s.cmd]
                elif s.cmd == 0x48 and s.n >= 40: k = s.n - 40; data = b"\xFF"
                elif s.cmd == 0x03 and s.n >= 32: k = s.n - 32
                if k is not None:
                    i = k >> 3
                    b = data[i % len(data)] if data else s.mem[(s.addr + i) % 0x400000]
                    s.bit = b >> (7 - (k & 7)) & 1

    def intacta(s):
        """Fuera de nuestras zonas, lo de antes"""
        return bytes(s.mem[:0x0E0000]) == s.cal[:0x0E0000] and bytes(s.mem[0x100000:0x3E0000]) == s.cal[0x100000:0x3E0000]


class Radio(Machine):
    """La máquina del diagnóstico, más el PLL y las esperas de la flash que pone radio/src/reloj.c (120 MHz)."""
    ALLOWED = Machine.ALLOWED + [(0x40023C00, 0x40023C04), (0x40000400, 0x40000450), (0x40026000, 0x40026120), (0x40003C00, 0x40003C10)]
    AUDIO_N = 512

    def __init__(s, *a, nor_mem=None, **k):
        super().__init__(*a, **k)
        s.chips.remove(s.nor); s.nor = NORW(s, nor_mem); s.chips.insert(3, s.nor)
        s.psr = 0x150
        s.dma_pos = 0; s.dma_credito = 0; s.dma_perdidas = 0; s.dma_hechas = 0; s.audio = []
        s.u.mmio_map(0x40026000, 0x1000, s.rd, 0x40026000, s.wr, 0x40026000)          # DMA1 (con su DMAMUX)

    def gps_ready(s):
        """La del diagnóstico, con el divisor de 9600 bd a 120 MHz (12 500) además del de 8 MHz (833)"""
        ok = s.gps and s.level((B_, 9)) and s.regs.get(0x40004408) in (833, 12500) and s.regs.get(0x4000440C, 0) & 0x2004 == 0x2004
        return ok and s.cyc >= s.gps_t

    def dma_vivo(s):
        """El anillo de audio.c corre si están el DMA (canal 1 por el DMAMUX con el ADC1), el ADC con TMR3 y TMR3"""
        r = s.regs.get
        return r(0x40026008, 0) & 1 and r(0x40026104, 0) & 0xFF == 5 and r(0x40026100, 0) & 1 \
            and s.adc_cr2 & 0x3F000301 == 0x13000301 and r(0x40000400, 0) & 1 and r(0x40000404, 0) >> 4 & 7 == 2 \
            and r(0x40026010, 0) == 0x4001204C

    def da_tiempo(s, instrucciones):
        """Las muestras que el ADC habría convertido en ese tiempo (unas 10 000 instrucciones por muestra a 120 MHz)"""
        if s.dma_vivo(): s.dma_credito += instrucciones / int(os.environ.get('EMU_INSTR_MUESTRA', 10000))

    def dma_cuenta(s):
        n = int(s.dma_credito)
        if n > s.AUDIO_N: s.dma_perdidas += n - s.AUDIO_N
        base = s.regs.get(0x40026014, 0)
        for _ in range(min(n, s.AUDIO_N)):
            v = s.audio.pop(0) if s.audio else 2048 + (s.dma_hechas * 7919 % 41) - 20      # sin señal: un poco de ruido
            s.u.mem_write(base + 2 * s.dma_pos, struct.pack("<H", v & 0xFFF))
            s.dma_pos = (s.dma_pos + 1) % s.AUDIO_N; s.dma_hechas += 1
        s.dma_credito -= n
        return s.AUDIO_N - s.dma_pos

    @emu.Machine.guard
    def rd(s, u, off, size, base):
        a = base + off
        if a == 0x40023800:                       # CRM_CTRL: HICK estable, y el PLL estable si está encendido
            v = s.regs.get(a, 0) | 2
            return v | (1 << 25) if v & (1 << 24) else v & ~(1 << 25)
        if a == 0x40023C00: return s.psr
        if a == 0x40012000: return 0x46                       # ADC1_STS: listo, y conversiones ordinaria y preempt hechas
        if a == 0x40012008: return s.adc_cr2 & ~0x4040000C     # ADC1_CTRL2 tal cual, sin los bits que se borran solos
        if a == 0x4001203C:                                   # ADC1_PDT1: la del canal del grupo preempt
            s.adc_ch = s.regs.get(0x40012038, 0) & 31
            return super().rd(u, 0x4001204C - base, size, base)
        if a == 0x4002600C: return s.dma_cuenta() if s.dma_vivo() else s.regs.get(a, 0)
        if a == 0x40026034:                                   # canal 3 del DMA1: lo que llega por el cable (radio/src/cable.c)
            r = s.regs.get
            if not (r(0x40026030, 0) & 1): return r(a, 0)
            if r(0x40026030, 0) & 0xFFE != 0xA0 or r(0x4002610C, 0) != 0x72 or not r(0x40011414, 0) & 0x40 or r(0x40026038, 0) != 0x40011404:
                raise Violation(f"DMA del cable mal puesto: C3CTRL {r(0x40026030, 0):04X}, MUX {r(0x4002610C, 0):02X}, CTRL3 {r(0x40011414, 0):04X}")
            n = 512; s.c3 = getattr(s, "c3", 0)
            while s.rxq: s.u.mem_write(r(0x4002603C, 0) + s.c3, bytes([s.rxq.pop(0)])); s.c3 = (s.c3 + 1) % n
            return n - s.c3
        if a == 0x40003C08: return 0x02                       # SPI3_STS: vacío y sin trabajo
        return super().rd(u, off, size, base)

    # --- SPI3 y canal 2 del DMA1 hacia la pantalla (radio/src/placa.c) ---
    def spi_listo(s):
        """SPI3 maestro y en marcha, solo emisión, PB3 y PB5 en la función alternativa 6"""
        cr1, mux = s.regs.get(0x40003C00, 0), s.regs.get(0x40020420, 0)
        return cr1 & 0xC044 == 0xC044 and s.mode((B_, 3)) == 2 and s.mode((B_, 5)) == 2 \
            and mux >> 12 & 15 == 6 and mux >> 20 & 15 == 6

    def spi_dt(s, v):
        lcd = getattr(s, "lcd", None)
        if lcd is None or not s.spi_listo() or s.level(lcd.CS): return
        if s.regs.get(0x40003C00, 0) & (1 << 11): lcd.byte(v >> 8 & 0xFF); lcd.byte(v & 0xFF)
        else: lcd.byte(v & 0xFF)

    def spi_dma(s):
        r = s.regs.get; ctrl = r(0x4002601C, 0)
        if not (ctrl & 1 and r(0x40026108, 0) & 0xFF == 15 and r(0x40026100, 0) & 1 and r(0x40003C04, 0) & 2): return
        if ctrl & 0xF90 != 0x590 or r(0x40026024, 0) != 0x40003C0C or not r(0x40003C00, 0) & (1 << 11):
            raise Violation(f"DMA de la pantalla mal puesto: C2CTRL {ctrl:04X}, PADDR {r(0x40026024, 0):08X}, SPI {r(0x40003C00, 0):04X}")
        base, n = r(0x40026028, 0), r(0x40026020, 0)
        s.spi_puntos = getattr(s, 'spi_puntos', 0) + n
        for i in range(n): s.spi_dt(struct.unpack("<H", s.u.mem_read(base + 2 * i, 2))[0])
        s.regs[0x40026020] = 0

    @emu.Machine.guard
    def wr(s, u, off, size, val, base):
        if base + off == 0x40003C0C: s.spi_dt(val); return
        if base + off == 0x4002601C: super().wr(u, off, size, val, base); s.spi_dma(); return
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
        s.dormida = False; s.en_reposo = 0; s.ordenes = []

    def edge(s, pin, v):
        if pin == s.CS and v: s.n = s.sh = 0
        if pin != s.SCK or not v or s.m.level(s.CS): return
        s.sh = (s.sh << 1 | s.m.level(s.MOSI)) & 0xFF; s.n += 1
        if s.n < 8: return
        b, s.n, s.sh = s.sh, 0, 0
        s.byte(b)

    def byte(s, b):
        """Un byte con el DC del momento: por los bits a mano (edge) o por el SPI3 (Radio.spi_dt)"""
        if not s.m.level(s.DC):
            s.cmd, s.args, s.hi = b, [], None
            s.ordenes.append(b)
            if b == 0x29: s.on = True
            if b == 0x28: s.on = False
            if b == 0x10: s.dormida = True
            if b == 0x11: s.dormida = False
            if b == 0x2C: s.x, s.y = s.x0, s.y0
            return
        if s.cmd == 0x2C:
            if s.hi is None: s.hi = b; return
            if s.y <= s.y1 and s.y < 320 and s.x < 240: s.fb[s.y][s.x] = s.hi << 8 | b; s.pixels += 1; s.en_reposo += s.dormida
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


def crc_x25(b):
    c = 0xFFFF
    for x in b:
        c ^= x
        for _ in range(8): c = c >> 1 ^ 0x8408 if c & 1 else c >> 1
    return c ^ 0xFFFF


def ax25(origen, destino, info):
    """Una trama UI de AX.25 (sin FCS), como la entrega el decodificador"""
    def dir(t, ultima):
        c, _, ssid = t.partition("-")
        return bytes(ord(x) << 1 for x in c.ljust(6)) + bytes([0x60 | int(ssid or 0) << 1 | ultima])
    return dir(destino, 0) + dir(origen, 1) + b"\x03\xf0" + info


def acars_audio(b):
    """Un bloque de ACARS (de tras SOH al ETX, sin paridad) en MSK de 2400 Bd a 12 kHz, en cuentas del ADC"""
    par = lambda c: c | (0 if bin(c).count("1") & 1 else 0x80)
    b = bytes(par(c) for c in b); crc = 0
    for c in b:
        crc ^= c
        for _ in range(8): crc = crc >> 1 ^ 0x8408 if crc & 1 else crc >> 1
    todo = bytes([0xAB, 0x2A, 0x16, 0x16, 0x01]) + b + bytes([crc & 255, crc >> 8, 0x7F])
    bits = [1] * 128 + [c >> i & 1 for c in todo for i in range(8)]
    x, f, antes = [2048] * 600, 0.0, 1
    for v in bits:
        for _ in range(5): f += 2 * math.pi * (2400 if v == antes else 1200) / 12000; x.append(2048 + int(500 * math.sin(f)))
        antes = v
    return x + [2048] * 600

def afsk1200(trama, hz=12000, flags=40):
    """Bell 202 con fase continua: HDLC, relleno de bits, NRZI (un 0 cambia de tono); 12 bits como los del ADC"""
    f = trama + struct.pack("<H", crc_x25(trama))
    bits, unos = [], 0
    for x in f:
        for i in range(8):
            b = x >> i & 1; bits.append(b); unos = unos + 1 if b else 0
            if unos == 5: bits.append(0); unos = 0
    flag = [0, 1, 1, 1, 1, 1, 1, 0]
    todo = flag * flags + bits + flag * 4
    tono, fase, sal, t = 1200, 0.0, [], 0.0
    for b in todo:
        if not b: tono = 3400 - tono
        t += hz / 1200
        while len(sal) < round(t):
            fase += 2 * math.pi * tono / hz; sal.append(int(2048 + 450 * math.sin(fase)))
    return [2048] * 1200 + sal + [2048] * 1200


def llama(m, sym, fn, *args, centinela=0x0803F800):
    """Ejecuta una función de la emisora y vuelve donde estaba (registros y pila intactos)"""
    regs = [m.u.reg_read(r) for r in range(emu.A.UC_ARM_REG_R0, emu.A.UC_ARM_REG_R12 + 1)]
    sp, lr, xpsr = m.u.reg_read(emu.A.UC_ARM_REG_SP), m.u.reg_read(emu.A.UC_ARM_REG_LR), m.u.reg_read(emu.A.UC_ARM_REG_XPSR)
    m.u.reg_write(emu.A.UC_ARM_REG_SP, (sp - 64) & ~7)
    for i, v in enumerate(args): m.u.reg_write(emu.A.UC_ARM_REG_R0 + i, v)
    m.u.reg_write(emu.A.UC_ARM_REG_LR, centinela | 1)
    m.u.emu_start(sym[fn] | 1, centinela, count=2_000_000)
    if m.fault: raise m.fault
    r0 = m.u.reg_read(emu.A.UC_ARM_REG_R0)
    for r, v in zip(range(emu.A.UC_ARM_REG_R0, emu.A.UC_ARM_REG_R12 + 1), regs): m.u.reg_write(r, v)
    m.u.reg_write(emu.A.UC_ARM_REG_SP, sp); m.u.reg_write(emu.A.UC_ARM_REG_LR, lr); m.u.reg_write(emu.A.UC_ARM_REG_XPSR, xpsr)
    return r0


def desplazamiento(campo):
    """offsetof(mando_t, campo) para el Cortex-M4, con el compilador cruzado"""
    raiz = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    src = f'#include <stddef.h>\n#include "mando.h"\nchar off_[offsetof(mando_t, {campo}) + 1];\n'
    inc = [f"-I{os.path.join(raiz, d)}" for d in ("emisora/src", "emisora/gui", "core/src", "core/wavexplus/src", "core/port/src")]
    obj = os.path.join(tempfile.mkdtemp(), "off.o")
    subprocess.run(["arm-none-eabi-gcc", "-mcpu=cortex-m4", "-mthumb", "-fno-common", *inc, "-isystem",
                    os.path.join(raiz, "core/port/libre"), "-x", "c", "-c", "-", "-o", obj], input=src.encode(), check=True)
    nm = subprocess.run(["arm-none-eabi-nm", "-S", obj], capture_output=True, text=True, check=True).stdout
    return int(nm.split()[1], 16) - 1


def corre(m, instrucciones, trozo=2_000_000):
    """Sigue la emisora, con el reloj del ADC al paso de las instrucciones"""
    for _ in range(0, instrucciones, trozo):
        try: m.u.emu_start(m.at | 1, 0xFFFFFFFF, count=trozo)
        except emu.UcError as e: raise m.fault or Violation(f"{e} en {m.u.reg_read(emu.A.UC_ARM_REG_PC):08X}")
        if m.fault: raise m.fault
        m.at = m.u.reg_read(emu.A.UC_ARM_REG_PC); m.da_tiempo(trozo)


def main():
    path = sys.argv[1]
    image = open(path, "rb").read()
    assert len(image) == 246 * 1024, "tamaño de la imagen"
    elf = os.path.join(os.path.dirname(path), "radio.elf")
    nm = subprocess.run(["arm-none-eabi-nm", elf], capture_output=True, text=True, check=True).stdout
    sym = {n: int(a, 16) & ~1 for a, _, n in re.findall(r"^(\w+) (\w) (\w+)$", nm, re.M)}
    # con el mismo nombre en dos archivos («m», en main.c y en sinad.c), la más grande
    nm = subprocess.run(["arm-none-eabi-nm", "-S", "--size-sort", elf], capture_output=True, text=True, check=True).stdout
    sym.update({n: int(a, 16) & ~1 for a, n in re.findall(r"^(\w+) \w+ \w (\w+)$", nm, re.M)})
    sin_gps = os.environ.get("EMU_SIN_GPS") == "1"           # una RT-880 sin GPS
    m = Radio(image, sym, skip_lcd=False, step=6000, gps=not sin_gps)      # 120 MHz: 15 veces más ciclos por lectura del reloj
    lcd = LCD(m); m.chips.append(lcd); m.lcd = lcd
    # Hasta la primera pantalla: en la radio va a 8 MHz y el perro guardián salta a los ~6 s sin alimentarlo. Con más
    # de 30 millones de instrucciones antes de pintar, la pantalla se quedaba negra (2026-12-29)
    primera = {}
    m.u.hook_add(emu.UC_HOOK_CODE, lambda u, a, sz, _: primera.setdefault("n", hechas[0]), begin=sym["refrescar"], end=sym["refrescar"])
    hechas = [0]
    pc = m.pc
    while "n" not in primera and hechas[0] < 200_000_000:
        try: m.u.emu_start(pc | 1, 0xFFFFFFFF, count=500_000)
        except emu.UcError as e: raise m.fault or Violation(f"{e} en {m.u.reg_read(emu.A.UC_ARM_REG_PC):08X}")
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
    if sin_gps:              # la RT-880 solo se distingue en esto: lo demás ya lo prueba la otra vuelta, y son 15 minutos
        van = 0
        while (visto := bytes(m.out).decode("ascii", "replace")).count("RT-880G emisora ") < 2 and van < 3_000_000_000: corre(m, 20_000_000); van += 20_000_000
        corre(m, 20_000_000); visto = bytes(m.out).decode("ascii", "replace")
        assert "GPS: no contesta" in visto, "sin GPS, la emisora no lo dice"
        print("GPS: sin él, lo dice (RT-880)\nemulación de la emisora sin GPS: todo correcto"); return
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
    # y suena seguido: el altavoz no se vuelve a callar ni se toca el BK4819 en cada vuelta (picotazos, 2026-12-31)
    corre(m, 60_000_000)
    calla = []
    ap = m.u.hook_add(emu.UC_HOOK_CODE, lambda *_: calla.append(m.level((F_, 8))), begin=sym["bk_off"], end=sym["bk_off"])
    nivel = []
    for _ in range(100): corre(m, 1_000_000, 1_000_000); nivel.append(m.level((F_, 8)))
    m.u.hook_del(ap)
    assert not calla, f"el BK4819 se apaga {len(calla)} veces mientras suena la radio comercial"
    assert all(nivel), f"altavoz callado {nivel.count(0)} de {len(nivel)} veces en la radio comercial"
    print("radio FM comercial: el altavoz sigue encendido, sin cortes")
    print(f"radio FM comercial: SI4732 encendido y en 98,0 MHz tras {van / 1e6:.0f} millones de instrucciones")
    # RDS por el SI4732: nombre, texto y otra red (EON), como los da FM_RDS_STATUS
    assert bytes([0x12, 0, 0x15, 0x02, 0xFA, 0x01]) in m.si.cmds, "RDS sin activar en el SI4732"
    pi, ps, rt = 0xE21A, b"MAR FM  ", b"SUENA LA RADIO\r "
    w = lambda t: t[0] << 8 | t[1]
    vuelta = [(pi, 10 << 5 | i, 0xE0CD, w(ps[2 * i:]), 0) for i in range(4)]
    vuelta += [(pi, 2 << 12 | 10 << 5 | i, w(rt[4 * i:]), w(rt[4 * i + 2:]), 0) for i in range(4)]
    vuelta += [(pi, 14 << 12 | 10 << 5 | i, w(b"MAR NEWS"[2 * i:]), 0xE21B, 0) for i in range(4)]        # por turno, como las emisoras
    texto = lambda n, k: bytes(m.u.mem_read(sym[n], k)).split(b"\0")[0]
    for _ in range(6): m.si.rds += vuelta; corre(m, 60_000_000)
    van = 0
    while m.si.rds and van < 1_500_000_000: corre(m, 50_000_000); van += 50_000_000
    assert not m.si.rds, f"quedan {len(m.si.rds)} grupos RDS sin leer"
    assert texto("rds_ps", 9) == ps or texto("ps_fast", 9) == ps, f"nombre RDS: {texto('rds_ps', 9)} {texto('ps_fast', 9)}"
    assert texto("rds_rt", 65).startswith(b"SUENA LA RADIO"), f"texto RDS: {texto('rds_rt', 65)}"
    assert b"MAR NEWS" in bytes(m.u.mem_read(sym["on"], 200)), "la otra red (EON) no llega"
    print("RDS: nombre, texto y EON leídos del SI4732")
    # APRS por PA5: el VFO a 144,800 MHz en APRS (AFSK 1200, decodificado en el procesador), y por el anillo del DMA una
    # baliza. Ha de llegar a aprs_oida() entera y sin perder muestras
    m.adc_fijo = {}
    assert "audio de PA5 por DMA" in out, out
    vfo = sym["m"] + desplazamiento("vfo")
    assert llama(m, sym, "vfo_poner", vfo, 144_800_000) and llama(m, sym, "vfo_modo_poner", vfo, 5), "VFO en APRS"
    oidas = []
    def oye(u, a, sz, _):
        p, n = u.reg_read(emu.A.UC_ARM_REG_R1), u.reg_read(emu.A.UC_ARM_REG_R2)
        oidas.append(bytes(u.mem_read(p, n)))
    m.u.hook_add(emu.UC_HOOK_CODE, oye, begin=sym["aprs_oida"], end=sym["aprs_oida"])
    corre(m, 40_000_000)
    assert m.dma_vivo(), "el anillo del ADC por DMA no está en marcha: " + " ".join(f"{a:08X}={m.regs.get(a, 0):08X}" for a in (0x40026008, 0x40026100, 0x40026104, 0x40026010, 0x40000400, 0x40000404)) + f" CTRL2={m.adc_cr2:08X}"
    assert m.bka.reg[0x2B] == 0xC700, f"APRS sin el audio plano: 0x2B = {m.bka.reg[0x2B]:04X}"
    sintonias = sum(w[0] == 0x38 for w in m.bka.writes)
    assert llama(m, sym, "vfo_modo_poner", vfo, 0), "VFO en FM"
    corre(m, 40_000_000); assert m.bka.reg[0x2B] == 0xC000, "en FM de voz el chip sigue sin su desénfasis"
    assert llama(m, sym, "vfo_modo_poner", vfo, 5), "VFO otra vez en APRS"
    corre(m, 40_000_000); assert m.bka.reg[0x2B] == 0xC700, "al volver a APRS no vuelve el audio plano"
    assert sum(w[0] == 0x38 for w in m.bka.writes) == sintonias, "cambiar el audio vuelve a sintonizar"
    print("audio del chip: plano en APRS, normal en FM, sin volver a sintonizar")
    # AM, banda lateral y telegrafía por el BK4819: oscilador, filtro y audio de cada una, y al volver a FM, limpio
    def en(hz, modo):
        assert llama(m, sym, "vfo_poner", vfo, hz) and llama(m, sym, "vfo_modo_poner", vfo, modo), (hz, modo)
        corre(m, 60_000_000); r = m.bka.reg
        return (r[0x39] << 16 | r[0x38]) * 10, r[0x47], r[0x43], r[0x7E], r.get(0x73, 0) & 0x10, r[0x33]
    assert en(121_500_000, 1) == (121_500_000, 0x6740, 0x3048, 0xB02E, 0, 0x10), "AM"
    # canal de 8,33 kHz: el dial dice 132,010 y el chip va a 132,0083, con el filtro estrecho; y el que acaba en .005, igual
    assert en(132_010_000, 1)[:3] == (132_008_330, 0x6740, 0x2058), "canal de 8,33 kHz"
    assert en(118_005_000, 1)[:3] == (118_000_000, 0x6740, 0x2058), "118.005 es 118,0000 con el filtro estrecho"
    assert en(121_500_000, 1)[:3] == (121_500_000, 0x6740, 0x3048), "vuelta a un canal de 25 kHz"
    assert m.bka.reg[0x2B] == 0xC100, "AM con el desénfasis de la FM"
    assert m.bka.reg[0x48] == 0xB3AC, f"AM sin el audio subido: 0x48 = {m.bka.reg[0x48]:04X}"
    # AM filter = Factory: la receta de la 1.16 (el filtro de la FM, la ganancia automática del chip, su audio y el AFC)
    am_aire = sym["m"] + desplazamiento("aj.son.am_aire")
    m.u.mem_write(am_aire, b"\2"); corre(m, 60_000_000); r = m.bka.reg
    assert (r[0x47], r[0x43], r[0x7E], r[0x2B], r.get(0x73, 0) & 0x10) == (0x6740, 0x3028, 0x302E, 0xC000, 0), f"AM como la 1.16: {r[0x47]:04X} {r[0x43]:04X} {r[0x7E]:04X} {r[0x2B]:04X}"
    m.bka.reg[0x67] = 260; corre(m, 200_000_000)
    assert m.bka.reg[0x13] < 0x100, f"AM como la 1.16: la ganancia del programa no baja: {m.bka.reg[0x13]:03X}"
    m.bka.reg[0x67] = 100; m.u.mem_write(am_aire, b"\0"); corre(m, 60_000_000)
    assert (m.bka.reg[0x43], m.bka.reg[0x7E], m.bka.reg[0x2B]) == (0x3048, 0xB02E, 0xC100), "al volver de Factory, la AM de antes"
    print("AM filter = Factory: los registros de la 1.16, y vuelta")
    # el BK4819 no devuelve en 0x7E lo escrito (emu.py lo imita): eso no puede dejar la AM sin receptor, ni llenar la traza
    sal = bytes(m.out).decode("ascii", "replace")
    assert "norx " not in sal and "reg 47" not in sal, [t for t in sal.splitlines() if t.startswith(("norx", "reg"))][:3]
    assert en(144_300_000, 3) == (144_300_000, 0x6540, 0x2048, 0xB02E, 0x10, 0x10), "USB"
    assert en(28_500_000, 2) == (28_500_000, 0x6540, 0x2048, 0xB02E, 0x10, 0x01), "LSB"
    assert en(144_050_000, 4) == (144_049_300, 0x6540, 0x0048, 0xB02E, 0x10, 0x10), "CW"
    m.bka.reg[0x67] = 260; corre(m, 200_000_000)            # una señal enorme: la ganancia baja sola
    assert m.bka.reg[0x13] < 0x100, f"la ganancia no baja: {m.bka.reg[0x13]:03X}"
    # afinar 100 Hz: solo se mueve el oscilador; ni reinicio del chip, ni ganancia desde cero, ni altavoz callado
    g13 = m.bka.reg[0x13]; k = len(m.bka.writes)
    assert m.level((F_, 8)), "CW con señal: el altavoz tendría que estar abierto"
    calla = []
    ap = m.u.hook_add(emu.UC_HOOK_CODE, lambda *_: calla.append(1) if not m.level((F_, 8)) else None, begin=sym["bk_afina"], end=sym["bk_afina"] + 200)
    assert llama(m, sym, "vfo_poner", vfo, 144_050_100); corre(m, 20_000_000); m.u.hook_del(ap)
    w = [x[0] for x in m.bka.writes[k:]]
    assert (m.bka.reg[0x39] << 16 | m.bka.reg[0x38]) * 10 == 144_049_400 and m.bka.reg[0x30] == 0xBFF1, "no afina"
    assert not calla and m.level((F_, 8)), "afinar calla el altavoz"
    assert 0x00 not in w and 0x47 not in w and m.bka.reg[0x13] <= g13 + 0x40, f"afinar reinicia el receptor: {[hex(x) for x in w]}"
    print("CW: afinar 100 Hz mueve solo el oscilador, sin cortes")
    m.bka.reg[0x67] = 100
    assert llama(m, sym, "vfo_poner", vfo, 14_200_000) and llama(m, sym, "vfo_modo_poner", vfo, 3)
    corre(m, 60_000_000); assert m.bka.reg[0x30] == 0, "en onda corta el BK4819 tiene que estar apagado"
    assert en(144_800_000, 0)[:4] == (144_800_000, 0x6140, 0x3028, 0), "FM después de banda lateral"
    assert llama(m, sym, "vfo_modo_poner", vfo, 5); corre(m, 40_000_000)
    print("AM, USB, LSB y CW: oscilador, filtro y ganancia en su sitio; onda corta, apagado; y la FM vuelve limpia")
    # VOR: en 113,1 MHz AM el audio va al lector de la identificación (que usa la RAM del de APRS); luego, el APRS otra vez
    leidas = []
    m.u.hook_add(emu.UC_HOOK_CODE, lambda u, *_: leidas.append(u.reg_read(emu.A.UC_ARM_REG_R1)), begin=sym["vorid_muestras"], end=sym["vorid_muestras"])
    assert en(113_100_000, 1)[:2] == (113_100_000, 0x6740), "VOR en AM"
    m.audio = [int(3000 * math.sin(2 * math.pi * 1020 * i / 12000)) for i in range(6000)]
    k = sum(leidas); corre(m, 80_000_000)
    assert sum(leidas) - k > 2000, f"el audio no llega al lector de VOR: {sum(leidas) - k} muestras"
    assert llama(m, sym, "vfo_poner", vfo, 144_800_000) and llama(m, sym, "vfo_modo_poner", vfo, 5); m.audio = []
    corre(m, 60_000_000)
    print("VOR: el audio de AM llega al lector de la identificación")
    # ACARS: un bloque hecho aquí, por PA5, en 131,725 MHz; sale en la lista y por el cable
    raiz = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    fns = re.findall(r"FN_\w+", re.search(r"enum \{(.*?)N_FN", open(os.path.join(raiz, "emisora/src/funciones.h"), encoding="utf-8").read(), re.S)[1])
    llama(m, sym, "mando_funcion", sym["m"], fns.index("FN_ACARS")); corre(m, 40_000_000)
    assert m.bka.reg[0x47] == 0x6740, "ACARS en AM"
    m.audio = acars_audio(b"2.EC-MLP\x15H13\x02M01AIB3952RT-880G POR PA5\x03"); k = len(m.out); corre(m, 10_000 * len(m.audio) + 60_000_000)
    ac = [t for t in bytes(m.out[k:]).decode("ascii", "replace").splitlines() if t.startswith("acars ")]
    assert ac and "131.725" in ac[0] and "EC-MLP IB3952 H1 DN RT-880G POR PA5" in ac[0], f"ACARS: {ac}"
    print("ACARS por el cable:", ac[0])
    m.u.mem_write(sym["m"] + desplazamiento("v.cual"), b"\0"); m.audio = []; corre(m, 60_000_000)
    # DIAG en FM con un tono de 1 kHz: SINAD en la pantalla y en la traza; al salir, la RAM vuelve al de APRS (la baliza, abajo)
    raiz = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    fns = re.findall(r"FN_\w+", re.search(r"enum \{(.*?)N_FN", open(os.path.join(raiz, "emisora/src/funciones.h"), encoding="utf-8").read(), re.S)[1])
    m.u.mem_write(sym["m"] + desplazamiento("v.cual"), b"\0"); corre(m, 10_000_000)      # fuera de la radio comercial: vuelve a la frecuencia de antes
    assert en(145_500_000, 0)[0] == 145_500_000, "FM"
    llama(m, sym, "mando_funcion", sym["m"], fns.index("FN_DIAG")); corre(m, 20_000_000)
    al = random.Random(880)
    m.audio = [2048 + int(600 * math.sin(2 * math.pi * 1000 * i / 12000) + al.gauss(0, 60)) for i in range(37000)]
    k = len(m.out); corre(m, 400_000_000)
    lineas = bytes(m.out[k:]).decode("ascii", "replace").splitlines()
    sys.path.insert(0, os.path.join(raiz, "tools")); import traza
    s = [x for x in map(traza.lee, lineas) if x and x["modo"] == "sinad"]
    s.sort(key=lambda x: x["sinad"]); assert s and 15.5 < s[-1]["sinad"] < 18.5, f"SINAD: {[x for x in lineas if 'sinad' in x]}"
    fm = [x for x in map(traza.lee, lineas) if x and x["modo"] == "fm"]
    assert fm and {"dbm", "noise", "glitch", "snr", "quiet", "gain", "sq"} <= set(fm[0]) and fm[0]["mhz"] == 145.5, f"traza: {lineas[-6:]}"
    af = sorted(x["af"] for x in fm if "af" in x)       # sin muestras en ese segundo (aquí el tiempo va a saltos), la línea no lo lleva
    assert af and 400 <= af[-1] <= 450, f"audio de PA5 en la traza: {af} (un tono de 600 de pico y ruido de 60: unos 428): {[x for x in lineas if x.startswith('fm')]}"
    m.u.mem_write(sym["m"] + desplazamiento("v.cual"), b"\0"); m.audio = []
    assert llama(m, sym, "vfo_poner", vfo, 144_800_000) and llama(m, sym, "vfo_modo_poner", vfo, 5); corre(m, 60_000_000)
    print(f"DIAG: SINAD de {s[-1]['sinad']} dB (esperado, unos 17), audio de {af[-1]} (esperado, unos 428) y traza que tools/traza.py entiende")
    baliza = ax25("EA7JRS-9", "APLJRT", b"!3631.80N/00617.00W>RT-880G por PA5")
    m.audio = afsk1200(baliza); n = len(m.audio)
    antes = m.dma_hechas; corre(m, 10_000 * n + 40_000_000)
    assert m.dma_hechas - antes >= n, f"solo {m.dma_hechas - antes} muestras leídas de {n}"
    assert not m.dma_perdidas, f"{m.dma_perdidas:.0f} muestras perdidas: la emisora no vacía el anillo a tiempo"
    assert baliza in oidas, f"la baliza no llega a aprs_oida(): {oidas}"
    m.audio = []; corre(m, 10_000_000)
    aprs = [t for t in bytes(m.out).decode("ascii", "replace").splitlines() if t.startswith("aprs ")]
    assert len(aprs) == 1 and re.fullmatch(r"aprs 144\.800000 EA7JRS-9 ax25 clean dBm -\d+ km (-|\d+\.\d) via -", aprs[0]), f"la trama no sale bien por el cable: {aprs}"
    print("APRS por el cable:", aprs[0])
    out = bytes(m.out).decode("ascii", "replace")
    ver = re.search(r"RT-880G emisora (\S+) ", out)[1]
    assert out.count("RT-880G emisora " + ver) == 2, "la versión no se repite a los 10 s"
    assert image.count(ver.encode() + b"\0") >= 1 and b"0.1.0-dev" not in image, "About no lleva la versión de la compilación"
    assert "GPS: no contesta" not in out, "el GPS simulado manda NMEA y la emisora dice que no hay"
    assert "GPS: contesta" in out, "la emisora no dice que hay GPS"; print("GPS: detectado (RT-880G)")
    print(f"APRS por PA5: baliza decodificada ({n} muestras a 12 kHz, ninguna perdida)")
    # KISS (Settings > System > Cable): la trama oída sale como KISS y nada más por el cable; lo que manda el PC entra
    # entero por el anillo del DMA, con sus órdenes, y no se emite (la emisión está cerrada)
    cable = sym["m"] + desplazamiento("aj.cable")
    def cuenta(n): return struct.unpack("<H", m.u.mem_read(sym[n], 2))[0]
    def kiss(b, orden=0): return b"\xC0" + bytes([orden]) + b.replace(b"\xDB", b"\xDB\xDD").replace(b"\xC0", b"\xDB\xDC") + b"\xC0"
    m.u.mem_write(cable, b"\x01"); corre(m, 40_000_000); k = len(m.out)
    otra = ax25("EA7JRS-9", "APLJRT", b"!3631.80N/00617.00W>KISS \xC0 y \xDB por el cable")
    m.audio = afsk1200(otra); corre(m, 10_000 * len(m.audio) + 60_000_000); m.audio = []
    corre(m, 700_000_000)                    # pasa el minuto: ni la pila ni el GPS han de salir por el cable
    assert bytes(m.out[k:]) == kiss(otra), f"por el cable, en KISS: {bytes(m.out[k:])!r}"
    assert cuenta("kiss_oidas") == 1
    larga = ax25("EA7JRS-7", "APZ880", b"}" + bytes(range(32, 127)) * 3 + b"\xC0\xDB")
    m.rxq += b"texto antes de la primera bandera" + kiss(b"\x32", 1) + kiss(b"\x80", 2) + kiss(larga) + kiss(b"no es AX.25, pero viene como datos") + kiss(otra)
    corre(m, 60_000_000)
    assert (cuenta("kiss_del_pc"), cuenta("kiss_malas")) == (2, 1), f"del PC: {cuenta('kiss_del_pc')} tramas, {cuenta('kiss_malas')} malas"
    par = bytes(m.u.mem_read(sym["kiss_par"], 5)); assert par[:2] == b"\x32\x80", f"TXDELAY y P: {par.hex()}"
    assert bytes(m.u.mem_read(sym["kiss_rx"] + 1, len(otra))) == otra, "la trama del PC no entra igual"
    assert bytes(m.out[k:]) == kiss(otra), "la emisora contesta algo por el cable al recibir del PC"
    m.u.mem_write(cable, b"\x00"); corre(m, 40_000_000)
    assert bytes(m.out[k:]).startswith(kiss(otra) + b"cable: traza\r\n"), "al volver a la traza no lo dice"
    print(f"KISS: trama oída al PC ({len(kiss(otra))} bytes), {len(larga)} bytes del PC por el anillo, órdenes, y nada emitido")
    # MDC-1200 (radio/src/mdc.c): en FM de voz, la ráfaga de identificación de una grabación real sale por el cable;
    # en modo APRS no se busca
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools")); import mdc1200
    rafaga = [2048 + v for v in mdc1200.modula(mdc1200.trama(0x01, 0x80, 0x6513), fs=12000, nivel=500)]
    k = len(m.out); m.audio = [2048] * 600 + rafaga; corre(m, 10_000 * len(m.audio) + 60_000_000); m.audio = []
    assert b"mdc " not in bytes(m.out[k:]), "MDC-1200 leído en modo APRS"
    assert llama(m, sym, "vfo_poner", vfo, 145_500_000) and llama(m, sym, "vfo_modo_poner", vfo, 0); corre(m, 60_000_000)
    k = len(m.out); m.audio = [2048] * 600 + rafaga; corre(m, 10_000 * len(m.audio) + 60_000_000); m.audio = []
    dicho = [s for s in bytes(m.out[k:]).decode("ascii", "replace").splitlines() if s.startswith("mdc ")]
    assert dicho == ["mdc 145.500000 op 01 arg 80 unit 6513 st 00"], f"MDC-1200 por el cable: {dicho}"
    assert llama(m, sym, "vfo_poner", vfo, 144_800_000) and llama(m, sym, "vfo_modo_poner", vfo, 5); corre(m, 60_000_000)
    print("MDC-1200:", dicho[0])
    # Reposo de la pantalla (reposo.h): con Backlight a 5 s, la luz se apaga y la pantalla duerme (28h y 10h) sin que
    # se le mande nada más; con la luz otra vez, 11h y 29h y vuelve a pintar
    luz = sym["m"] + desplazamiento("aj.luz")
    m.u.mem_write(luz, b"\x00"); corre(m, 100_000_000); assert not lcd.dormida      # si ya dormía, despierta
    m.u.mem_write(luz, b"\x01")
    lcd.ordenes = []; van = 0
    while not lcd.dormida and van < 3_000_000_000: corre(m, 50_000_000); van += 50_000_000
    assert lcd.dormida and lcd.ordenes[-2:] == [0x28, 0x10], f"la pantalla no duerme: {lcd.ordenes[-6:]}"
    assert not m.level((A_, 4)), "luz de la pantalla encendida en reposo"
    corre(m, 200_000_000)
    assert lcd.en_reposo == 0 and lcd.ordenes[-1] == 0x10, f"tráfico con la pantalla dormida: {lcd.en_reposo} puntos, {lcd.ordenes[-4:]}"
    m.u.mem_write(luz, b"\x00")
    corre(m, 100_000_000)
    assert not lcd.dormida and lcd.on and lcd.ordenes[len(lcd.ordenes) - lcd.ordenes[::-1].index(0x10):][:2] == [0x11, 0x29], f"no despierta: {lcd.ordenes[-6:]}"
    assert m.level((A_, 4)), "la luz no vuelve"
    print(f"pantalla: duerme con la luz apagada tras {van / 1e6:.0f} millones de instrucciones, sin tráfico, y despierta")
    ebss, estack = sym["_ebss"], 0x2000BFF8
    ram = m.u.mem_read(ebss, estack - ebss)
    free = 0
    while free + 4 <= len(ram) and struct.unpack_from("<I", ram, free)[0] == STACK_MARK: free += 4
    print(f"pila: {estack - ebss} bytes, sin tocar {free} (usados como mucho {estack - ebss - free})")
    dichas = re.findall(r"stack (\d+) of (\d+)", bytes(m.out).decode("ascii", "replace"))
    assert dichas and int(dichas[-1][1]) == estack - ebss and 0 < int(dichas[-1][0]) <= estack - ebss - free + 64, f"la pila que dice la radio: {dichas[-3:]}"
    assert free >= 1024, "menos de 1 KB de margen en la pila"
    bk = [w for w in m.bka.writes if w[0] == 0x38]
    assert m.mode((F_, 8)) == 1, "PF8 (amplificador de audio) no es salida: el altavoz no puede sonar"
    assert os.environ.get("EMU_PANTALLA_BITS") or getattr(m, "spi_puntos", 0) >= 240 * 320, "la pantalla no va por el SPI3 y el DMA"
    print(f"pantalla: {lcd.pixels} puntos enviados ({getattr(m, 'spi_puntos', 0)} por el SPI3 y el DMA); BK4819 A sintonizado {len(bk)} veces")
    if len(sys.argv) > 2: lcd.ppm(sys.argv[2]); print("pantalla guardada en", sys.argv[2])
    # Guardado (docs/GUARDADO.md): con la batería bien, la calibración queda protegida por el chip (registro 1 = 0x68),
    # la zona se estrena con su marca, un ajuste cambiado se guarda a los 2 s, nada cambia fuera de nuestras zonas, y al
    # volver a encender la radio el ajuste está
    assert "flash: se guarda; calibracion protegida por el chip" in out, "la emisora no abre la flash para guardar"
    assert m.nor.sr1 == 0x68 and m.nor.bloqueados >= 1, f"sin la prueba de la protección o sin proteger: registro 1 = {m.nor.sr1:02X}"
    assert bytes(m.nor.mem[0x3FF000:0x3FF010]) == b"RT880G EA7JRS v1", "sin la marca de la zona"
    luz, guardar = sym["m"] + desplazamiento("aj.luz"), sym["m"] + desplazamiento("guardar")
    m.u.mem_write(luz, b"\x03"); llama(m, sym, "ajustes_sella", sym["m"] + desplazamiento("aj")); m.u.mem_write(guardar, b"\x01")
    g0 = m.nor.grabados; van = 0
    while m.nor.grabados == g0 and van < 2_000_000_000: corre(m, 50_000_000); van += 50_000_000
    assert m.nor.grabados > g0, "el ajuste cambiado no se guarda"
    corre(m, 100_000_000)
    assert m.nor.intacta(), "la flash ha cambiado fuera de nuestras zonas"
    m2 = Radio(image, sym, skip_lcd=False, step=6000, gps=not sin_gps, nor_mem=m.nor.mem)
    lcd2 = LCD(m2); m2.chips.append(lcd2); m2.lcd = lcd2
    m2.at = m2.pc; corre(m2, 60_000_000)
    assert m2.u.mem_read(luz, 1) == b"\x03", f"tras apagar y encender, el ajuste no vuelve: {m2.u.mem_read(luz, 1).hex()}"
    print(f"guardado: calibración protegida (registro 1 = 68), ajuste guardado tras {van / 1e6:.0f} millones de instrucciones y recuperado al encender")
    # con la batería baja (6,6 V) no se escribe nada, ni la prueba de la protección
    m3 = Radio(image, sym, skip_lcd=False, step=6000, gps=not sin_gps); m3.adc_fijo = {7: 1100}
    lcd3 = LCD(m3); m3.chips.append(lcd3); m3.lcd = lcd3
    m3.at = m3.pc; corre(m3, 60_000_000)
    out3 = bytes(m3.out).decode("ascii", "replace")
    assert "flash: sin guardar, bateria baja" in out3 and m3.nor.sr1 == 0 and not m3.nor.grabados and not m3.nor.borrados, "con la batería baja se escribe la flash"
    print("guardado: con la batería baja, nada")
    print("emulación de la emisora: todo correcto")


if __name__ == "__main__":
    main()
