#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Flash, RAM e instrucciones por muestra de cada módulo en un Cortex-M4 (Unicorn).

Cuenta instrucciones, no ciclos: el porcentaje de CPU supone 1,5 ciclos por instrucción,
que hay que confirmar en la radio. Falla si algo pasa de los límites."""
import os
import random
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_MCLASS, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_SP, UC_CPU_ARM_CORTEX_M4, UC_ARM_REG_XPSR

AQUI = os.path.dirname(os.path.abspath(__file__))
os.chdir(os.path.dirname(AQUI))
S = "wavexplus/src/"
AX = ["ax25.c", "fx25.c", "il2p.c"]
RELOJ = "uint32_t board_ticks(void) { return 0; }\n"
HORA = '#include "ui.h"\nradio_view_t rv;\n'
RX = "static void rx(const uint8_t *f, int l, int k, int e, void *c) { (void)f; (void)l; (void)k; (void)e; (void)c; }\n"
TLE = ("1 25544U 98067A   26339.00491399  .00008056  00000-0  15037-3 0  9996", "2 25544  51.6302 174.7198 0007324  96.2338 263.9486 15.49722988598233")
SAT = ('#include "sats.h"\n#include "flash.h"\n#include "mini.h"\nint az;\nint flash_read(uint32_t d, void *b, uint32_t n) { static const char *const l[2] = { "' + TLE[0] + '", "' + TLE[1] + '" };\n'
       'uint8_t *p = b; memset(p, 0, n); if (n == 12) { memcpy(p, "WXTL", 4); p[4] = 1; p[8] = 176; } else { memcpy(p + 16, l[0], 69); memcpy(p + 86, l[1], 69); } return 1; }\n')
MODULOS = {
    "Filtro CW + ZIN": (["adsp.c"], '#include "adsp.h"\n', "adsp_set(ADSP_CLEAN);", "adsp_run(x, n, 1);"),
    "SSB 300-2700 + AGC + blanker": (["adsp.c"], '#include "adsp.h"\n', "adsp_set(ADSP_CLEAN); adsp_opts(1, 1);", "adsp_run(x, n, 2);"),
    "Notch adaptativo": (["adsp.c"], '#include "adsp.h"\n', "adsp_set(ADSP_NOTCH);", "adsp_run(x, n, 0);"),
    "Notch + reductor espectral": (["adsp.c"], '#include "adsp.h"\n', "adsp_set(ADSP_BOTH2);", "adsp_run(x, n, 0);"),
    "APRS 1200 (AFSK, FX.25, IL2P)": (["afsk.c"] + AX, '#include "afsk.h"\nstatic void f(const uint8_t *a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }\n', "afsk_init(f);", "afsk_samples(x, n);"),
    "APRS 1200 señal débil (12 kHz)": (["../../src/afsk12.c"] + AX, '#include "../src/afsk12.h"\nstatic void f(const uint8_t *a, int b, int c) { (void)a; (void)b; (void)c; }\n', "afsk12_inicio(f);", "afsk12_muestras(x, n); afsk12_muestras(x, n / 2); afsk12_trabaja(120 * 33);"),
    "FSK 9600 de señal débil (48 kHz)": (["../../src/afsk12.c"] + AX, '#include "../src/afsk12.h"\nstatic void f(const uint8_t *a, int b, int c) { (void)a; (void)b; (void)c; }\n', "g3ruh_inicio(f);", "for (int k = 0; k < 6; k++) g3ruh_muestras(x, n); afsk12_trabaja(480 * 3);"),
    "APRS 300 bd de onda corta": (["../../src/afsk300.c"] + AX, '#include "../src/afsk300.h"\nstatic void f(const uint8_t *a, int b, int c) { (void)a; (void)b; (void)c; }\n', "afsk300_inicio(f);", "afsk300_muestras(x, n);"),
    "FSK 4800 (solo RX)": (["fsk48.c"] + AX, '#include "fsk48.h"\nstatic ax25_fec_t fec;\n' + RX, "fsk48_rx_start(&fec, rx, 0);", "fsk48_samples(x, n);"),
    "DTMF, MDC, CW y 121,5": (["analog.c"], '#include "analog.h"\n' + RELOJ, "an_clear();", "an_samples(x, n);"),
    "CTCSS y DCS": (["tonefind.c"], '#include "tonefind.h"\n', "tonefind_reset();", "tonefind_samples(x, n);"),
    "SAME": (["same.c"], '#include "same.h"\n', "same_reset();", "same_samples(x, n);"),
    "DSC / LSD": (["dsc.c"], '#include "dsc.h"\n', "dsc_start();", "dsc_samples(x, n);"),
    "Radiobaliza 406": (["b406.c"], '#include "b406.h"\n', "b406_reset();", "b406_samples(x, n);"),
    "POCSAG": (["pocsag.c"], '#include "pocsag.h"\n' + HORA, "", "pocsag_samples(x, n);"),
    "FLEX 1600": (["flex.c", "pocsag.c"], '#include "flex.h"\n' + HORA, "", "flex_samples(x, n);"),
    "SSTV": (["sstv.c"], '#include "sstv.h"\nvoid sstv_row(const uint16_t *p, int a, int b) { (void)p; (void)a; (void)b; }\n', "sstv_reset();", "sstv_samples(x, n);"),
    "SSDV (FSK 4800)": (["ssdv.c", "rs8.c"], '#include "ssdv.h"\nstatic void px(int x, int y, int w, int h, const color_t *p) { (void)x; (void)y; (void)w; (void)h; (void)p; }\n', "ssdvrx_start(4800); ssdv_dec_reset();", "uint8_t p[256]; ssdvrx_samples(x, n); if (ssdvrx_take(p)) ssdv_dec_packet(p, px);"),
    "VOR (a 24 kHz)": (["../../src/vor.c"], '#include "../src/vor.h"\nstatic void id(const int16_t *x, int n) { (void)x; (void)n; }\n', "vor_inicio();", "vor_muestras(x, n, id); vor_muestras(x, n, id); vor_muestras(x, n, id);"),
    "Identificación de VOR": (["../../src/vorid.c"], '#include "../src/vorid.h"\n', "vorid_inicio();", "vorid_muestras(x, n);"),
    "Satélites (un cálculo)": (["sats.c", "sgp4.c", "fmath.c"], SAT, "sats_init();", "look_t L; look(&sats[0], 2461380.5 + x[0] * 1e-5, 36.5, -6.3, 0.05, &L); az = (int)doppler(145800000u, L.rate_kms, 0); if (n > 1000) sats_step(2461380.5, 36.5, -6.3, 1);"),
    "RDS (grupos)": (["rds.c"], '#include "rds.h"\n', "rds_reset();", "rds_group(0, (uint16_t)x[0], (uint16_t)x[1], (uint16_t)x[2], (uint16_t)x[3]);"),
    "Manipulador CW": (["cwkeyer.c"], '#include "cwkeyer.h"\n', "", "cwkeyer_tick(1, n & 1, 0);"),
    "Corrector de reloj": (["../../src/reloj_audio.c"], '#include "../src/reloj_audio.h"\nstatic reloj_audio_t r; static void s(const int16_t *a, int b) { (void)a; (void)b; }\n', "reloj_audio_inicio(&r, 9000);", "reloj_audio_muestras(&r, x, n, s);"),
}
CF = ("-std=gnu11 -O2 -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin -ffunction-sections -fdata-sections "
      "-fno-tree-loop-distribute-patterns -w -I" + S + " -Iport/libre -Iport/src -Itest").split()
LD = """ENTRY(empezar)
SECTIONS { . = 0x08000000; .text : { KEEP(*(.arnes)) *(.text*) *(.rodata*) } . = 0x20000000; .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }
"""
BUF, PILA, FIN, BLOQUE = 0x30000000, 0x30010000, 0x08FFFFF0, 80
MAX_CPU, MAX_RAM = 65, 7500         # % de 48 MHz en el peor bloque de 10 ms; bytes de un módulo


def orden(*a):
    r = subprocess.run(a, capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"{' '.join(a[:1])}: {r.stderr[:2000]}")
    return r.stdout


def medir(i, nombre):
    fuentes, cab, ini, paso = MODULOS[nombre]
    c = f"build/m{i}.c"
    with open(c, "w") as f:
        f.write(f"#include <stdint.h>\n{cab}__attribute__((section(\".arnes\"))) void empezar(void) {{ {ini} }}\n"
                f"__attribute__((section(\".arnes\"))) void paso(int16_t *x, int n) {{ (void)x; (void)n; {paso} }}\n")
    with open("build/m.ld", "w") as f:
        f.write(LD)
    elf = f"build/m{i}.elf"
    orden("arm-none-eabi-gcc", *CF, "-nostdlib", "-Wl,--gc-sections", "-Tbuild/m.ld", "-Wl,-upaso", "-o", elf, c,
          *[S + x for x in fuentes], S + "mini.c", "-lgcc")
    t, d, b = map(int, orden("arm-none-eabi-size", elf).splitlines()[1].split()[:3])
    orden("arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", elf, "build/m.t")
    orden("arm-none-eabi-objcopy", "-O", "binary", "-j", ".data", elf, "build/m.d")
    sim = {p[2]: int(p[0], 16) for p in (l.split() for l in orden("arm-none-eabi-nm", elf).splitlines()) if len(p) == 3}
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
    u.mem_map(0x08000000, 0x01000000)
    u.mem_map(0x20000000, 0x20000)
    u.mem_map(BUF, 0x20000)
    u.mem_write(0x08000000, open("build/m.t", "rb").read())
    if d:
        u.mem_write(0x20000000, open("build/m.d", "rb").read())
    cuenta = [0]
    hondo = [PILA]

    def una(uc, dir_, tam, _):
        cuenta[0] += 1
        if cuenta[0] & 7 == 0:
            hondo[0] = min(hondo[0], uc.reg_read(UC_ARM_REG_SP))
    u.hook_add(UC_HOOK_CODE, una)

    def llamar(fn, a=0, b_=0):
        cuenta[0] = 0
        u.reg_write(UC_ARM_REG_SP, PILA)
        u.reg_write(UC_ARM_REG_LR, FIN | 1)
        u.reg_write(UC_ARM_REG_R0, a)
        u.reg_write(UC_ARM_REG_R1, b_)
        u.emu_start(sim[fn] | 1, FIN)
        return cuenta[0]
    llamar("empezar")
    azar = random.Random(1)
    v = []
    for _ in range(40):              # 0,4 s de ruido fuerte
        x = [max(-32768, min(32767, int(azar.gauss(0, 6000)))) for _ in range(BLOQUE)]
        u.mem_write(BUF, struct.pack(f"<{BLOQUE}h", *x))
        v.append(llamar("paso", BUF, BLOQUE))
    por_muestra = "muestra" not in nombre and nombre not in ("RDS (grupos)", "Manipulador CW", "Satélites (un cálculo)")
    return t, d + b, PILA - hondo[0], sum(v) / len(v), max(v), por_muestra


def main():
    mal = 0
    print(f"{'módulo':32}{'flash':>7}{'RAM':>7}{'pila':>6}{'instr/muestra':>15}{'CPU a 48 MHz':>14}{'peor 10 ms':>12}")
    for i, n in enumerate(MODULOS):
        t, r, p, med, peor, pm = medir(i, n)
        cpu, pico = (100 * k * 1.5 / 480000 for k in (med, peor))
        if pm:
            print(f"{n:32}{t:7}{r:7}{p:6}{med / BLOQUE:15.0f}{cpu:13.1f}%{pico:11.1f}%")
        else:
            print(f"{n:32}{t:7}{r:7}{p:6}{med:15.0f}{'(cada vez)':>14}")
        if r > MAX_RAM or (pm and pico > MAX_CPU):
            print("   PASA DEL LÍMITE")
            mal = 1
    return mal


if __name__ == "__main__":
    sys.exit(main())
