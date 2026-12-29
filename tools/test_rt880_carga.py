#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pruebas de rt880_carga.py con un cargador de arranque de mentira que hace lo que dicen el actualizador y nicsure."""
import hashlib, os, struct, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rt880_carga as k, rt880_copia as c


class Cargador:
    """El de Radtel: contesta 06 a lo que entiende y escribe los bloques en orden; FF si la suma no cuadra."""
    def __init__(self, semilla=0x52, calla_en=None, bloqueo=False):
        self.s, self.calla_en, self.buf, self.flash, self.borrada, self.fin, self.preps = semilla, calla_en, b"", bytearray(), False, False, 0
        self.log = []; self.bloqueo = bloqueo
    def write(self, t):
        t = bytes(t); self.log.append(t[:4])
        ok = (sum(t[:-1]) + self.s) & 255 == t[-1]
        if not ok: self.buf += b"\xff"; return len(t)
        if t[0] == 0x39 and t[3] == 0x10: self.preps += 1; self.buf += b"\x06"
        elif t[0] == 0x39 and t[3] == 0x55: self.borrada = True; self.flash = bytearray(); self.buf += b"\x06"
        elif t[0] == 0x57 and self.borrada and len(t) == 1028:
            assert t[1:3] == bytes([(len(self.flash) >> 8) & 255, len(self.flash) & 255])     # 16 bits que dan la vuelta
            if self.calla_en is not None and len(self.flash) // 1024 == self.calla_en: return len(t)
            self.flash += t[3:-1]; self.buf += b"\x06"
        elif t[0] == 0x39 and t[3] == 0xEE: self.fin = True; self.buf += b"\x06"
        return len(t)
    def read(self, n): r, self.buf = self.buf[:n], self.buf[n:]; return r
    def close(self): pass


def imagen():
    return struct.pack("<II", 0x2000C000, 0x08002901) + b"\0" * 0x100 + b"\x70\x47" + bytes(range(256)) * 978 + b"\xff" * (246 * 1024 - 0x10A - 256 * 978)


class T(unittest.TestCase):
    def test_tramas(self):
        self.assertEqual(k.preparar(0x52).hex(), "39330510d3")        # las de la ficha 11
        self.assertEqual(k.borrar(0x52).hex(), "3933055518")
        self.assertEqual(k.final(0x52).hex(), "393305eeb1")

    def test_carga(self):
        img = imagen(); r = Cargador(); vistos = []
        self.assertTrue(k.Cargador(r, espera=0.01, avance=vistos.append).carga(img))
        self.assertEqual(bytes(r.flash), img); self.assertTrue(r.fin); self.assertEqual(r.preps, 2); self.assertEqual(vistos[-1], 246)
        r0 = Cargador(semilla=0); self.assertTrue(k.Cargador(r0, semilla=0, espera=0.01).carga(img)); self.assertEqual(bytes(r0.flash), img)

    def test_fallos(self):
        img = imagen()
        with self.assertRaises(c.CopyError): k.Cargador(Cargador(semilla=0), espera=0.01, llamada=0.5).carga(img)    # otra semilla: FF al preparar
        r = Cargador(calla_en=100)
        with self.assertRaises(c.CopyError) as e: k.Cargador(r, espera=0.01).carga(img)
        self.assertIn("bloque 101", str(e.exception))

        class Mudo(Cargador):
            def write(self, t): return len(t)
        with self.assertRaises(c.CopyError): k.Cargador(Mudo(), espera=0.01, llamada=0.5).carga(img)

        class Tarde(Cargador):                      # no escucha hasta que se enciende, un rato después de empezar
            def __init__(self): super().__init__(); self.n = 0
            def write(self, t):
                self.n += 1
                return len(t) if self.n < 8 else super().write(t)
        r = Tarde(); self.assertTrue(k.Cargador(r, espera=0.01, llamada=5).carga(img)); self.assertEqual(bytes(r.flash), img)

    def test_que_imagen(self):
        img = imagen()
        d, f = k.que_imagen(img); self.assertTrue(f)                    # desconocida: no
        d, f = k.que_imagen(img, sin_firma=True); self.assertEqual(f, []); self.assertIn("sin firmar", d)
        d, f = k.que_imagen(img[:-1], sin_firma=True); self.assertTrue(f)                                   # forma mala: nunca
        d, f = k.que_imagen(img[:4] + struct.pack("<I", 0x08000101) + img[8:], sin_firma=True); self.assertTrue(f)   # al cargador
        nic = "/tmp/radtel/nic/RT-880-V1.16.bin"
        if os.path.exists(nic):
            d, f = k.que_imagen(open(nic, "rb").read()); self.assertEqual(f, []); self.assertIn("1.16", d)

    def test_main_no_carga_sin_confirmar(self):
        with tempfile.TemporaryDirectory() as t:
            p = os.path.join(t, "x.bin"); open(p, "wb").write(imagen())
            self.assertEqual(k.main(["cargar", "COM_NO", p]), 1)                    # sin --sin-firma, no pasa
            p2 = os.path.join(t, "y.bin"); open(p2, "wb").write(imagen()[:-5])
            self.assertEqual(k.main(["cargar", "COM_NO", p2, "--sin-firma"]), 1)    # forma mala


if __name__ == "__main__":
    unittest.main()
