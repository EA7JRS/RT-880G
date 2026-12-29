#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pruebas de rt880_carga.py con un cargador de arranque de mentira que hace lo que dicen el actualizador y nicsure."""
import hashlib, os, struct, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rt880_carga as k, rt880_copia as c


class Cargador:
    """El de Radtel, como en la captura USB: 06 a lo que entiende, dos 06 tras el último bloque, 87 a un bloque que falla."""
    def __init__(self, semilla=0x52, calla_en=None, rechaza=(), con=b"\x87"):
        self.s, self.calla_en, self.rechaza, self.con = semilla, calla_en, list(rechaza), con
        self.buf, self.flash, self.borrada, self.preps, self.log, self.borrados = b"", bytearray(), False, 0, [], 0
    def write(self, t):
        t = bytes(t); self.log.append(t[:4])
        if (sum(t[:-1]) + self.s) & 255 != t[-1]: return len(t)          # suma mal: calla
        if t[0] == 0x39 and t[3] == 0x10: self.preps += 1; self.buf += b"\x06"
        elif t[0] == 0x39 and t[3] == 0x55: self.borrada = True; self.borrados += 1; self.flash = bytearray(); self.buf += b"\x06"
        elif t[0] == 0x39 and t[3] == 0xEE: raise AssertionError("el actualizador 1.16 no manda trama final")
        elif t[0] == 0x57 and self.borrada and len(t) == 1028:
            n = len(self.flash) // 1024
            assert t[1:3] == bytes([(len(self.flash) >> 8) & 255, len(self.flash) & 255])     # 16 bits que dan la vuelta
            if self.calla_en == n: return len(t)
            if self.rechaza and self.rechaza[0] == n: self.rechaza.pop(0); self.borrada = False; self.buf += self.con; return len(t)
            self.flash += t[3:-1]; self.buf += b"\x06\x06" if len(self.flash) == 246 * 1024 else b"\x06"
        return len(t)
    def read(self, n): r, self.buf = self.buf[:n], self.buf[n:]; return r
    def reset_input_buffer(self): self.buf = b""
    def close(self): pass


class Eco:
    def __init__(self): self.buf = b""
    def write(self, t): self.buf += bytes(t); return len(t)
    def read(self, n): r, self.buf = self.buf[:n], self.buf[n:]; return r


def imagen():
    return struct.pack("<II", 0x2000BFF8, 0x08002901) + b"\0" * 0x100 + b"\x70\x47" + bytes(range(256)) * 978 + b"\xff" * (246 * 1024 - 0x10A - 256 * 978)


class T(unittest.TestCase):
    def test_tramas(self):
        self.assertEqual(k.preparar(0x52).hex(), "39330510d3")        # las de la ficha 11
        self.assertEqual(k.borrar(0x52).hex(), "3933055518")
        self.assertEqual(k.final(0x52).hex(), "393305eeb1")       # existe, pero el actualizador 1.16 no la manda

    def test_carga(self):
        img = imagen(); r = Cargador(); vistos = []
        self.assertTrue(k.Cargador(r, espera=0.01, avance=vistos.append, pausa=0).carga(img))
        self.assertEqual(bytes(r.flash), img); self.assertEqual(r.preps, 3); self.assertEqual(vistos[-1], 246)
        self.assertEqual([x[0] for x in r.log[:4]], [0x39, 0x39, 0x39, 0x39]); self.assertEqual(r.log[3][3], 0x55)
        r0 = Cargador(semilla=0); self.assertTrue(k.Cargador(r0, semilla=0, espera=0.01, pausa=0).carga(img)); self.assertEqual(bytes(r0.flash), img)

    def test_rechazo_y_otra_vez(self):
        """Como en la captura: 87 al bloque 2, otra vez desde preparar; 87 al 3, otra vez; a la tercera, entera."""
        img = imagen(); r = Cargador(rechaza=(1, 2))
        self.assertTrue(k.Cargador(r, espera=0.01, pausa=0).carga(img)); self.assertEqual(bytes(r.flash), img); self.assertEqual(r.borrados, 3)
        with self.assertRaises(c.CopyError): k.Cargador(Cargador(rechaza=(1, 1, 1, 1, 1)), espera=0.01, pausa=0).carga(img)

    def test_callada_en_un_bloque(self):
        """En la radio: 87 al bloque 36, otra vez desde preparar, y sin respuesta al bloque 3: otra vez, y entera."""
        img = imagen(); r = Cargador(rechaza=(35,), calla_en=2)
        orig = r.write
        def w(t, _o=orig):
            n = _o(t)
            if r.calla_en is not None and len(r.flash) // 1024 == 2 and t[0] == 0x57 and r.borrados == 2: r.calla_en = None
            return n
        r.write = w
        self.assertTrue(k.Cargador(r, espera=0.01, pausa=0).carga(img)); self.assertEqual(bytes(r.flash), img)

    def test_07_tras_un_87(self):
        """En la radio: 87 al bloque 70, otra vez desde preparar, y 07 al bloque 80. El 07 también se repite."""
        img = imagen(); r = Cargador(rechaza=(69,)); r2 = Cargador(rechaza=(79,), con=b"\x07")
        self.assertTrue(k.Cargador(r, espera=0.01, pausa=0).carga(img))
        self.assertTrue(k.Cargador(r2, espera=0.01, pausa=0).carga(img)); self.assertEqual(bytes(r2.flash), img); self.assertEqual(r2.borrados, 2)

    def test_fallos(self):
        img = imagen()
        with self.assertRaises(c.CopyError): k.Cargador(Cargador(semilla=0), espera=0.01, pausa=0).carga(img)    # otra semilla: calla
        r = Cargador(calla_en=100)
        with self.assertRaises(c.CopyError) as e: k.Cargador(r, espera=0.01, pausa=0).carga(img)
        self.assertIn("bloque 101", str(e.exception))
        with self.assertRaises(k.Eco) as e: k.Cargador(Eco(), espera=0.01, pausa=0).carga(img)                 # lo de Manuel: el eco
        self.assertIn("39330510d3", str(e.exception))
        r = Eco(); r.write = lambda t: len(t)
        with self.assertRaises(c.CopyError): k.Cargador(r, espera=0.01, pausa=0).carga(img)                    # muda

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
