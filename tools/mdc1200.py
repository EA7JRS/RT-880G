#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""MDC-1200 (la señalización de Motorola: la ráfaga de identificación al pulsar o soltar el PTT) leída de un WAV.

    py tools\\mdc1200.py grabacion.wav [otra.wav ...]
    py tools\\mdc1200.py --autoprueba

Es el prototipo en el PC del decodificador de la emisora (docs/MDC1200.md): el formato está comprobado con
grabaciones reales, por su CRC. WAV de 16 bits, mono o estéreo, a cualquier velocidad de 8 kHz arriba.

El formato: 1200 bit/s; un 0 es un ciclo de 1200 Hz y un 1, ciclo y medio de 1800 Hz; antes de modular, cada bit se
suma (XOR) con el anterior. Tras el preámbulo, 40 bits de sincronía (07 09 2A 44 6F) y 112 de datos, entrelazados en
16 columnas de 7: 7 bytes (orden, argumento, unidad, CRC y estado) y otros 7 de paridad de un código convolucional
1/2 de K = 7. Los bytes van con el bit bajo primero. CRC-16 de la UIT invertido (0x8408), sobre los 4 primeros."""
import cmath
import math
import struct
import sys
import wave

SYNC = 0x07092A446F
ORDENES = {(0x01, 0x80): "PTT ID (al pulsar)", (0x01, 0x00): "PTT ID (al soltar)"}


def crc16(b):
    c = 0
    for x in b:
        c ^= x
        for _ in range(8):
            c = (c >> 1) ^ 0x8408 if c & 1 else c >> 1
    return c ^ 0xFFFF


def paridad(datos):
    """Los 7 bytes de paridad: cada bit, la suma de los datos de ese sitio y de 2, 5 y 6 sitios antes"""
    d = [b >> i & 1 for b in datos for i in range(8)]
    p = [d[n] ^ (d[n - 2] if n >= 2 else 0) ^ (d[n - 5] if n >= 5 else 0) ^ (d[n - 6] if n >= 6 else 0) for n in range(56)]
    return bytes(sum(p[q * 8 + r] << r for r in range(8)) for q in range(7))


def trama(orden, arg, unidad, estado=0):
    d = bytes([orden, arg, unidad >> 8, unidad & 255])
    c = crc16(d)
    d += bytes([c & 255, c >> 8, estado])
    return d + paridad(d)


def bits_de(t14):
    """Los 112 bits como salen al aire, ya entrelazados (sin la suma con el anterior)"""
    m = [b >> i & 1 for b in t14 for i in range(8)]
    o = [0] * 112
    for k in range(112):
        o[k] = m[(k % 16) * 7 + k // 16]
    return o


def de_bits(o):
    m = [0] * 112
    for k in range(112):
        m[(k % 16) * 7 + k // 16] = o[k]
    return bytes(sum(m[q * 8 + r] << r for r in range(8)) for q in range(14))


def modula(t14, fs=48000, preambulo=24, nivel=8000):
    b = [0] * preambulo + [SYNC >> i & 1 for i in range(39, -1, -1)] + bits_de(t14) + [0] * 8
    x, fase, antes = [], 0.0, 0
    for k, v in enumerate(b):
        tono, antes = v ^ antes, v
        while len(x) < (k + 1) * fs / 1200.0:
            fase += 2 * math.pi * (1800 if tono else 1200) / fs
            x.append(int(nivel * math.sin(fase)))
    return x


def lee(x, fs):
    """[(bit donde acaba la sincronía, los 14 bytes)] de las tramas con el CRC bueno"""
    n = fs / 1200.0
    def sumas(f):
        s, acc = [0j], 0j
        w = cmath.exp(-2j * math.pi * f / fs); r = 1 + 0j
        for v in x:
            acc += v * r; r *= w; s.append(acc)
        return s
    s12, s18 = sumas(1200), sumas(1800)
    halladas = {}
    pasos = max(int(n) // 4, 6)
    for f in range(pasos):
        ini = f * n / pasos
        nb = int((len(x) - ini) / n)
        tono = []
        for k in range(nb):
            a, b = int(ini + k * n), int(ini + (k + 1) * n)
            tono.append(1 if abs(s18[b] - s18[a]) > abs(s12[b] - s12[a]) else 0)
        bit, acc = [], 0
        for v in tono:
            acc ^= v; bit.append(acc)           # deshace la suma con el anterior; el arranque al revés da todo negado
        reg = 0
        for i, v in enumerate(bit):
            reg = (reg << 1 | v) & 0xFFFFFFFFFF
            neg = bin(reg ^ SYNC ^ 0xFFFFFFFFFF).count("1") <= 2
            if (bin(reg ^ SYNC).count("1") <= 2 or neg) and i + 113 <= len(bit):
                t = de_bits([q ^ neg for q in bit[i + 1:i + 113]])
                if crc16(t[:4]) == t[4] | t[5] << 8:
                    halladas.setdefault((int((ini + (i + 1) * n) / fs * 20), t), (i + 1, t))
    fuera, vistas = [], set()
    for (cuando, t), v in sorted(halladas.items()):
        if (cuando, t) in vistas or (cuando - 1, t) in vistas: continue
        vistas.add((cuando, t)); fuera.append((cuando / 20.0, t))
    return fuera


def dice(t):
    que = ORDENES.get((t[0], t[1]), "orden sin nombre aquí")
    fec = "paridad bien" if paridad(t[:7]) == t[7:] else "paridad con errores"
    return f"orden {t[0]:02X} arg {t[1]:02X} unidad {t[2]:02X}{t[3]:02X} estado {t[6]:02X}  {que}  ({fec})"


def wav(ruta):
    with wave.open(ruta, "rb") as w:
        if w.getsampwidth() != 2: raise SystemExit(f"{ruta}: hace falta un WAV de 16 bits")
        c, fs, d = w.getnchannels(), w.getframerate(), w.readframes(w.getnframes())
    v = struct.unpack("<%dh" % (len(d) // 2), d)
    return list(v[::c]), fs


def autoprueba():
    import random
    t = trama(0x01, 0x80, 0x6513)
    assert t.hex() == "018065135fd600658023eb05d32c", t.hex()       # grabación real: PTT ID de la unidad 6513
    assert trama(0x01, 0x00, 0x6522).hex() == "01006522b9fa006500117e31e922"   # otra real, con otra orden
    assert de_bits(bits_de(t)) == t
    rnd = random.Random(1200)
    for fs in (8000, 12000, 44100, 48000):
        for ruido in (0, 2500 if fs >= 12000 else 800):      # a 8 kHz un bit son 6,67 muestras: aguanta menos ruido
            x = [0] * 500 + modula(t, fs) + [0] * 300 + modula(trama(0x01, 0x00, 0x6513), fs)
            x = [v + int(rnd.gauss(0, ruido)) for v in x]
            r = lee(x, fs)
            assert [q[1] for q in r] == [t, trama(0x01, 0x00, 0x6513)], (fs, ruido, r)
    assert not lee([int(rnd.gauss(0, 3000)) for _ in range(48000)], 48000)     # ruido: nada
    assert "PTT ID (al pulsar)" in dice(t) and "paridad bien" in dice(t)
    print("mdc1200: autoprueba correcta")


def main():
    if sys.argv[1:] == ["--autoprueba"]: return autoprueba()
    if len(sys.argv) < 2: raise SystemExit(__doc__)
    for ruta in sys.argv[1:]:
        x, fs = wav(ruta)
        r = lee(x, fs)
        if not r: print(f"{ruta}: ninguna trama MDC-1200 con el CRC bueno")
        for cuando, t in r: print(f"{ruta}: {cuando:6.2f} s  {dice(t)}")


if __name__ == "__main__":
    main()
