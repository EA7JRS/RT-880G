#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pruebas de rt880_copia.py contra una radio simulada que falla de todas las formas previstas."""
import json, os, random, subprocess, sys, tempfile, threading, unittest, zlib
from pathlib import Path
import rt880_copia as c

GOOD = bytes([0x9A]) + random.Random(880).randbytes(c.SIZE - 1)


class Fake:
    """Radio de fábrica: solo contesta a tramas de lectura, y muere si recibe otra cosa."""
    def __init__(self, flash=GOOD, bad=None, connect=(6,), log=None):
        self.flash, self.bad, self.connect = flash, dict(bad or {}), list(connect)
        self.buf = b""; self.log = log if log is not None else []; self.closed = False; self.count = {}

    def write(self, p):
        p = bytes(p); self.log.append(p)
        if p == c.OPEN:
            r = self.connect.pop(0) if len(self.connect) > 1 else self.connect[0]
            if r is not None: self.buf += bytes([r])
        elif p != c.CLOSE:
            assert p[0] == 0x52 and len(p) == 4, p.hex()
            n = p[1] * 256 + p[2]; k = self.count[n] = self.count.get(n, 0) + 1
            f = p[:3] + self.flash[n * 1024:n * 1024 + 1024]; f += bytes([sum(f) & 255])
            kind, times = self.bad.get(n, (None, 0))
            if k <= times:
                f = {"suma": f[:-1] + bytes([f[-1] ^ 1]), "corta": f[:500], "nada": b"", "sobra": f + b"\0",
                     "otra": b"\x52\0\0" + f[3:]}[kind]
            self.buf += f
        return len(p)

    def read(self, n): r, self.buf = self.buf[:n], self.buf[n:]; return r
    def close(self): self.closed = True


class Tests(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory(); self.dir = Path(self.t.name) / "copia"
        self.real = c.Radio.receive                    # sin esperas reales: si no hay datos, no los habrá
        c.Radio.receive = lambda s, n, limit: s.port.read(n)
        self.tramo, c.TRAMO = c.TRAMO, 10 ** 9           # una radio de prueba por lectura; test_sigue prueba las sesiones cortas
    def tearDown(self): c.Radio.receive = self.real; c.TRAMO = self.tramo; self.t.cleanup()
    def copy(self, *radios):
        it = iter(radios); return c.copy(lambda: next(it), self.dir, gap=0, show=False, wait=0)

    def test_buena(self):
        log = []; r = [Fake(log=log), Fake(log=log)]
        ok, lines = self.copy(*r)
        self.assertTrue(ok, lines)
        self.assertEqual((self.dir / "copia-1.bin").read_bytes(), GOOD)
        self.assertEqual(log, ([c.OPEN] + [c.read_order(n) for n in range(4096)] + [c.CLOSE]) * 2)
        self.assertTrue(all(x.closed for x in r))
        if os.name == "posix": self.assertEqual((self.dir / "copia-1.bin").stat().st_mode & 0o77, 0)
        rep = "calibracion_crc32=%08X\r\n" % zlib.crc32(GOOD[:4096])
        self.assertTrue(c.examine(self.dir, rep)[0])
        self.assertFalse(c.examine(self.dir, "calibracion_crc32=00000000\r\n")[0])
        self.assertFalse(c.examine(self.dir, "")[0])
        with self.assertRaises(c.CopyError): self.copy(Fake())          # no pisa
        d = bytearray(GOOD); d[2_000_000] ^= 1
        (self.dir / "copia-2.bin").write_bytes(d)
        ok, lines = c.examine(self.dir); self.assertFalse(ok); self.assertIn("DAÑADA", lines[0])
        (self.dir / "manifiesto.json").write_text("[]"); self.assertFalse(c.examine(self.dir)[0])

    def test_puerto_caido(self):
        """Windows suelta el puerto a mitad («WriteFile failed … Acceso denegado»): se vuelve a abrir y sigue en el mismo bloque."""
        class Cae(Fake):
            def __init__(self, at, **k): super().__init__(**k); self.at = at; self.sent = 0
            def write(self, p):
                if p != c.OPEN and p != c.CLOSE:
                    self.sent += 1
                    if self.sent == self.at: raise OSError(13, "Acceso denegado")
                return super().write(p)
        c.time.sleep, dormir = (lambda s: None), c.time.sleep
        try:
            ok, lines = self.copy(Cae(700), Fake(), Cae(1900), Fake())
            self.assertTrue(ok, lines); self.assertEqual((self.dir / "copia-2.bin").read_bytes(), GOOD)
            self.dir = Path(self.t.name) / "otra"
            with self.assertRaises(c.CopyError): self.copy(*[Cae(5) for _ in range(8)])     # siempre cae: se rinde
        finally: c.time.sleep = dormir

    def test_radio_muda(self):
        """La radio calla a mitad (0 bytes, sin error del puerto): se reabre la sesión y sigue."""
        class Calla(Fake):
            def __init__(self, at, **k): super().__init__(**k); self.at = at; self.sent = 0
            def write(self, p):
                if p != c.OPEN and p != c.CLOSE:
                    self.sent += 1
                    if self.sent >= self.at: return len(p)          # ya no contesta
                return super().write(p)
        c.time.sleep, dormir = (lambda s: None), c.time.sleep
        try:
            ok, lines = self.copy(Calla(1236), Fake(), Fake()); self.assertTrue(ok, lines)
            self.dir = Path(self.t.name) / "medias"
            ok, lines = self.copy(Fake(bad={1376: ("corta", 3)}), Fake(), Fake()); self.assertTrue(ok, lines)    # a medias: también reabre
            self.assertEqual((self.dir / "copia-1.bin").read_bytes(), GOOD)
            self.dir = Path(self.t.name) / "otra"
            with self.assertRaises(c.CopyError): self.copy(*[Calla(3) for _ in range(8)])
            self.dir = Path(self.t.name) / "otra2"
            with self.assertRaises(c.CopyError) as e: self.copy(Fake(bad={7: ("suma", 9)}))   # basura no es «muda»: no reabre
            self.assertNotIsInstance(e.exception, c.Muda)
        finally: c.time.sleep = dormir

    def test_sigue(self):
        """Se corta y la radio ya no contesta: con --sigue se acaba la copia desde donde quedó, sin repetir lo leído."""
        class Calla(Fake):
            def __init__(self, at, **k): super().__init__(**k); self.at = at; self.sent = 0
            def write(self, p):
                if p != c.OPEN and p != c.CLOSE:
                    self.sent += 1
                    if self.sent >= self.at: return len(p)
                return super().write(p)
        c.time.sleep, dormir = (lambda s: None), c.time.sleep
        try:
            c.TRAMO = 512; r = Calla(1485 - 1024)                                               # cuenta desde su sesión
            it = iter([Fake(), Fake(), r] + [r] * 6)
            with self.assertRaises(c.CopyError): c.copy(lambda: next(it), self.dir, gap=0, show=False, wait=0)   # se calla y no vuelve
            self.assertEqual((self.dir / "copia-1.bin.incompleta").stat().st_size, 1484 * 1024)
            with self.assertRaises(c.CopyError): self.copy(Fake())                                              # sin --sigue no la toca
            log = []; f = Fake(log=log)
            ok, lines = c.copy(lambda: f, self.dir, gap=0, show=False, wait=0, sigue=True); self.assertTrue(ok, lines)
            leidos = [p for p in log if p[0] == 0x52]
            self.assertEqual(leidos[0], c.read_order(1484)); self.assertEqual(len(leidos), 4096 - 1484 + 4096)     # sigue, y luego la 2.ª entera
            self.assertEqual(sum(p == c.OPEN for p in log), 1 + (4096 - 1484 - 1) // c.TRAMO + 1 + 4095 // c.TRAMO)  # sesiones cortas
            self.assertEqual((self.dir / "copia-1.bin").read_bytes(), GOOD)
            (self.dir / "x.txt").write_text("x"); d = self.dir
            self.dir = Path(self.t.name) / "otra"; self.dir.mkdir(); (self.dir / "x.txt").write_text("x")
            with self.assertRaises(c.CopyError): c.copy(lambda: Fake(), self.dir, gap=0, show=False, wait=0, sigue=True)   # no es una copia
        finally: c.time.sleep = dormir

    def test_zona(self):
        self.assertIn("CON DATOS en 32 de 32", c.our_zone(GOOD))
        d = bytearray(b"\xff" * c.SIZE); d[c.DATA_END - 1] = 0; self.assertIn("VACÍA", c.our_zone(d))
        self.assertIn("en 1 de 32 sectores (0x0FF000)", c.our_zone(d, c.DATA, c.DATA_END))
        d[c.SIZE - 1] = 0xFE; self.assertIn("en 1 de 32 sectores (0x3FF000)", c.our_zone(d))
        lines = self.copy(Fake(), Fake())[1]
        for z in ("zona 0x0E0000-0x0FFFFF", "zona 0x3E0000-0x3FFFFF"): self.assertTrue(any(z in x for x in lines))

    def test_radtel(self):
        """El .exe de Radtel: Intel HEX en UTF-16 entre sus cadenas. Se prueba con uno de mentira (el de verdad no se
        sube: es de Radtel); con el 1.16 real da la imagen de nicsure, eaef215c…16bfc."""
        fw = random.Random(16).randbytes(3000)
        def rec(ty, ad, dat): b = bytes([len(dat), ad >> 8, ad & 255, ty]) + dat; return ":" + (b + bytes([-sum(b) & 255])).hex().upper()
        hx = rec(4, 0, b"\x08\x00") + "".join(rec(0, 0x2800 + i, fw[i:i + 16]) for i in range(0, len(fw), 16)) + rec(1, 0, b"")
        exe = self.dir.parent / "u.exe"; out = self.dir.parent / "u.bin"
        exe.write_bytes(b"MZ\0\0" + "basura".encode("utf-16-le") + hx.encode("utf-16-le") + b"\0\0\x01")
        self.assertFalse(c.radtel(exe, out))                             # no es una de fábrica, pero se saca bien
        img = out.read_bytes(); self.assertEqual(len(img), c.APP_SIZE); self.assertEqual(img[:3000], fw); self.assertEqual(set(img[3000:]), {0})
        import zipfile
        with zipfile.ZipFile(self.dir.parent / "u.zip", "w") as z: z.writestr("Readme.txt", "x"); z.writestr("RT-880 Upgrade.exe", exe.read_bytes())
        out.unlink(); self.assertFalse(c.radtel(self.dir.parent / "u.zip", out)); self.assertEqual(out.read_bytes(), img)    # el .zip, sin sacar el .exe
        exe.write_bytes(hx.replace("2800", "2C00", 1).encode("utf-16-le"))
        with self.assertRaises(c.CopyError): c.radtel(exe, out)          # la suma ya no cuadra
        exe.write_bytes(b"MZ nada")
        with self.assertRaises(c.CopyError): c.radtel(exe, out)

    def test_reintentos(self):
        bad = {0: ("suma", 2), 7: ("corta", 1), 99: ("nada", 2), 500: ("sobra", 1), 4095: ("otra", 1)}
        ok, lines = self.copy(Fake(bad=bad), Fake()); self.assertTrue(ok, lines)
        self.assertEqual(json.loads((self.dir / "manifiesto.json").read_text())["reintentos"], [7, 0])

    def test_fallo_definitivo(self):
        for i, kind in enumerate(("suma", "sobra", "otra")):      # «nada» y «corta» (la línea se corta) reabren: test_radio_muda
            self.dir = Path(self.t.name) / str(i); r = Fake(bad={3: (kind, 3)})
            with self.assertRaises(c.CopyError): self.copy(r)
            self.assertEqual(r.log[-1], c.CLOSE); self.assertTrue(r.closed)
            self.assertEqual([p.name for p in self.dir.iterdir()], ["copia-1.bin.incompleta"])
            self.assertFalse(c.examine(self.dir)[0])

    def test_abrir(self):
        self.dir = Path(self.t.name) / "a"; self.assertTrue(self.copy(Fake(connect=(0, None, 6)), Fake())[0])
        self.dir = Path(self.t.name) / "ff"; self.assertTrue(self.copy(Fake(connect=(0xFF, 0xFF, 6)), Fake())[0])     # FF sueltos: reintenta
        for i, bad in enumerate((None, 0, 0xFF, 0x15)):
            self.dir = Path(self.t.name) / f"x{i}"; r = Fake(connect=(bad,))
            with self.assertRaises(c.CopyError): self.copy(r)
            self.assertTrue(r.closed); self.assertNotIn(c.CLOSE, r.log)
            self.assertTrue(self.copy(Fake(), Fake())[0])       # se puede reintentar en la misma carpeta

    def test_distintas(self):
        for i, (at, word) in enumerate(((100, "CALIBRACIÓN"), (3_000_000, "1 bloques"))):
            self.dir = Path(self.t.name) / f"d{i}"; d = bytearray(GOOD); d[at] ^= 0x10
            ok, lines = self.copy(Fake(), Fake(bytes(d))); self.assertFalse(ok); self.assertIn(word, lines[0])

    def test_no_es_flash(self):
        for d in (b"\xFF" * c.SIZE, bytes(c.SIZE), b"\0" + GOOD[1:], b"\x9A" + bytes(4095) + GOOD[4096:],
                  GOOD[:c.SIZE // 2] * 2, GOOD[:-1]):
            self.assertTrue(c.problems(d))
        self.assertEqual(c.problems(GOOD), [])

    def test_solo_lectura(self):
        n = 0
        for a in range(256):
            for b in range(0, 256, 5):
                p = bytes([a, b, 7]); p += bytes([sum(p) & 255])
                if c.allowed(p): n += 1; self.assertTrue(a == 0x52 and b < 16)
        self.assertEqual(n, 4)
        for h in ("3933051 0D3", "3933055518", "393305EEB1", "5700000057", "40000040", ""):
            self.assertFalse(c.allowed(bytes.fromhex(h.replace(" ", ""))))
        self.assertFalse(c.allowed(b"\x57\0\0" + bytes(1024) + b"\x57"))
        f = Fake()
        with self.assertRaises(c.CopyError): c.Radio(f).send(b"\x39\x33\x05\x10\xD3")
        self.assertEqual(f.log, [])

    @unittest.skipUnless(os.name == "posix", "necesita un pseudoterminal")
    def test_programa_completo(self):
        """El programa de verdad, con pyserial, por un puerto serie simulado."""
        import pty, tty
        m, s = pty.openpty(); tty.setraw(s); f = Fake(); stop = threading.Event()
        def radio():
            pend = b""
            while not stop.is_set():
                try: pend += os.read(m, 4096)
                except OSError: return
                while pend:
                    n = 5 if pend[0] == 0x34 else 4
                    if len(pend) < n: break
                    f.write(pend[:n]); pend = pend[n:]
                    out = f.read(1 << 20)
                    while out: out = out[os.write(m, out):]
        threading.Thread(target=radio, daemon=True).start()
        code = ("import sys;sys.path.insert(0,%r);import rt880_copia as c;"
                "p=c.serial_port(%r);p.close();p.timeout=.0005\n"
                "def o():p.open();return p\n"
                "ok,l=c.copy(o,%r,gap=0.0005,show=False,wait=0);print(l);sys.exit(not ok)"
                % (os.path.dirname(os.path.abspath(__file__)), os.ttyname(s), str(self.dir)))
        r = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True, timeout=240)
        stop.set(); os.close(s)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertEqual((self.dir / "copia-2.bin").read_bytes(), GOOD)


if __name__ == "__main__":
    unittest.main()
