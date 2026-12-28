#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Copia de seguridad doble de la flash externa de la RT-880G, con el firmware de fábrica.

  rt880_copia.py puertos                         puertos serie del ordenador
  rt880_copia.py leer PUERTO CARPETA             dos lecturas completas y comparación (unos 15 min)
  rt880_copia.py comprobar CARPETA [--informe informe.txt]
  rt880_copia.py imagen archivo.bin              ¿es una imagen de fábrica conocida?
  rt880_copia.py radtel actualizador.zip salida.bin   la imagen de fábrica del actualizador oficial de Radtel (.zip o .exe)

Solo sabe LEER: el puerto rechaza cualquier trama que no sea abrir, leer un bloque o cerrar.
Protocolo de lectura del programa de fábrica: docs/drivers/07-flash-w25q32.md"""
import argparse, hashlib, json, os, re, sys, time, zlib
from datetime import datetime, timezone
from pathlib import Path

BLOCK, BLOCKS = 1024, 4096
SIZE = BLOCK * BLOCKS
CAL = 4096
ZONE = 0x3E0000         # ajustes y mensajes
DATA = 0x0E0000         # VOR del mundo (64 KB): en una radio real 0x3D0000 lleva voces de fábrica
DATA_END = DATA + 0x20000      # VOR (64 KB) y símbolos APRS (64 KB)
OPEN = bytes.fromhex("345205109b")
CLOSE = bytes.fromhex("345205ee79")
ACK = 0x06

FACTORY = {
    "eaef215cc7084dcd94281bbffb7ab6e2dd1e79ce135f01c90e3dbc691dd16bfc": "1.16 (250915)",
    "59f4e40989c8d28b8573a4f2a5b16defcb589a7dbb59adb1a3c628472b22696c": "1.15 (250612)",
    "c073f3dd7fbc362520889669228a42744a84a58c0b3709daab5af8eef403db0f": "1.14 (250612), RT-880 y RT-880G",
    "225c49e8ad7c6add8671893c5b80306ae020530dd59fe520549a33f0dcbc54d9": "1.12 (250530), RT-880G",
    "13999523e1eb678e8f6f5f4b385f0c835fbdf91e87545e1b09b9b5f039bcffd2": "1.12A (250530), RT-880",
}


class CopyError(Exception):
    pass


def read_order(block):
    b = bytes([0x52, block >> 8, block & 0xFF])
    return b + bytes([sum(b) & 0xFF])


def allowed(packet):
    if packet in (OPEN, CLOSE):
        return True
    return len(packet) == 4 and packet[0] == 0x52 and packet[1] * 256 + packet[2] < BLOCKS and sum(packet[:3]) & 0xFF == packet[3]


class Muda(CopyError):
    """La radio deja de contestar, del todo o a medias: se vuelve a abrir el puerto y la sesión, como si se hubiera caído."""


class Radio:
    """`port` necesita read(n), write(b), close() y timeout, como pyserial."""

    def __init__(self, port, gap=0.02):
        self.port, self.gap, self.opened, self.retries = port, gap, False, 0

    def send(self, packet):
        if not allowed(packet):
            raise CopyError("trama no permitida: esta herramienta solo lee")
        if self.port.write(packet) != len(packet):
            raise CopyError("el puerto no ha enviado la orden completa")

    def receive(self, n, limit):
        got, end = b"", time.monotonic() + limit
        while len(got) < n and time.monotonic() < end:
            got += self.port.read(n - len(got))
        return got

    def drain(self):
        """Hasta que la radio calle: así un resto no se confunde con la respuesta siguiente."""
        end = time.monotonic() + 3
        while self.receive(4096, 5 * self.gap):
            if time.monotonic() > end:
                raise CopyError("la radio no deja de enviar datos; ¿hay otro programa usando el puerto?")

    def open(self):
        oido = b""
        for _ in range(5):
            self.drain()
            self.send(OPEN)
            r = self.receive(1, 0.5)
            if r and r[0] == ACK:
                self.opened = True
                return
            oido += r                                # un 00 o un FF suelto (ruido al enchufar o al encender): otra vez
            time.sleep(10 * self.gap + 0.2)
        if oido.strip(b"\0\xff"):
            raise CopyError(f"respuesta inesperada al abrir: {oido.hex()}")
        raise CopyError("la radio no contesta" + (f" (solo ruido: {oido.hex()})" if oido else "") +
                        ". Apágala, quita la batería 10 s, enciéndela normal, SIN pulsar la PTT, con el firmware de fábrica, "
                        "y revisa cable y puerto")

    def block(self, n):
        why, mudo = "", True
        for attempt in range(3):
            if attempt:
                self.retries += 1
                self.drain()
            self.send(read_order(n))
            f = self.receive(BLOCK + 4, 3)
            mudo &= len(f) < BLOCK + 4           # nada o a medias: la línea se corta (no es una respuesta mala)
            if len(f) != BLOCK + 4: why = f"{len(f)} bytes de {BLOCK + 4}"
            elif f[:3] != read_order(n)[:3]: why = f"cabecera {f[:3].hex()}"
            elif sum(f[:-1]) & 0xFF != f[-1]: why = "suma incorrecta"
            elif self.receive(1, self.gap): why = "bytes de más"
            else: return f[3:-1]
        raise (Muda if mudo else CopyError)(f"bloque {n}: {why}, tres intentos")

    def finish(self):
        try:
            if self.opened:
                self.opened = False
                self.send(CLOSE)
                time.sleep(self.gap)
        finally:
            self.port.close()


def serial_port(name):
    try:
        import serial
    except ImportError:
        raise CopyError("falta pyserial: pip install pyserial")
    s = serial.Serial()
    s.port, s.baudrate, s.timeout, s.write_timeout = name, 115200, 0.02, 2
    s.rts = False
    if hasattr(s, "exclusive") and os.name == "posix":
        s.exclusive = True
    try:
        s.open()
    except (OSError, ValueError) as e:
        raise CopyError(f"no se puede abrir {name}: {e}")
    return s


def private_file(path):
    """Nunca pisa un archivo; en Linux y macOS, solo legible por su dueño."""
    return os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL | getattr(os, "O_BINARY", 0), 0o600), "wb")


RECONEXIONES = 5
TRAMO = 512         # bloques por sesión (casi un minuto): la de fábrica deja de contestar en sesiones largas


def one_pass(make_port, path, label, gap, show, sigue=False):
    part = path.with_name(path.name + ".incompleta")
    n0 = 0
    if sigue and part.exists():                     # lo ya leído vale: cada bloque se comprobó, y las dos copias se comparan al final
        n0 = min(part.stat().st_size // BLOCK, BLOCKS)
        if show and n0: print(f"{label}: sigo desde el bloque {n0} ({100 * n0 // BLOCKS} %)")
    radio = Radio(make_port(), gap)
    t0 = time.monotonic()
    vueltas = 0

    def reabre(cierra):
        try:
            if cierra and radio.opened: radio.send(CLOSE); time.sleep(radio.gap)
        except OSError: pass
        try: radio.port.close()
        except Exception: pass
        radio.opened = False
        time.sleep(1 if cierra else 2)
        radio.port = make_port()
        radio.open()

    try:
        radio.open()                                # antes que el archivo: si no contesta, no queda nada
        if n0:
            f = open(part, "r+b"); f.truncate(n0 * BLOCK); f.seek(n0 * BLOCK)
        else:
            f = private_file(part)
        with f:
            for n in range(n0, BLOCKS):
                if n > n0 and (n - n0) % TRAMO == 0: reabre(True)    # sesiones cortas
                while True:
                    try:
                        f.write(radio.block(n)); break
                    except (OSError, Muda) as e:    # Windows suelta el puerto a ratos («WriteFile failed», «Acceso denegado»), o calla
                        vueltas += 1
                        if vueltas > RECONEXIONES: raise CopyError(f"se ha cortado {vueltas} veces; la última: {e}")
                        if show: print(f"\n{label}: {'la radio no contesta' if isinstance(e, Muda) else 'el puerto se ha caído'} en el bloque {n} ({e}); lo vuelvo a abrir ({vueltas} de {RECONEXIONES})")
                        radio.retries += 1
                        reabre(False)
                if show and (n % 32 == 31):
                    left = (time.monotonic() - t0) / (n + 1 - n0) * (BLOCKS - n - 1)
                    print(f"\r{label}: {100 * (n + 1) // BLOCKS:3d} %, quedan {left / 60:4.1f} min ", end="", flush=True)
            f.flush()
            os.fsync(f.fileno())
    finally:
        if show: print()
        radio.finish()
    os.rename(part, path)
    return radio.retries


def sha(b): return hashlib.sha256(b).hexdigest()


def differences(a, b):
    return [n for n in range(BLOCKS) if a[n * BLOCK:(n + 1) * BLOCK] != b[n * BLOCK:(n + 1) * BLOCK]]


def problems(d):
    """Señales de que lo leído no es la flash de una radio que funciona."""
    out = []
    if len(d) != SIZE: return [f"mide {len(d)} bytes y deben ser {SIZE}"]
    if len(set(d)) == 1: return ["todos los bytes son iguales: no se ha leído la flash"]
    if d[0] != 0x9A: out.append(f"la calibración no empieza por 9A, sino por {d[0]:02X}")
    if len(set(d[:CAL])) < 8: out.append("la zona de calibración está casi vacía")
    if d[:SIZE // 2] == d[SIZE // 2:]: out.append("la segunda mitad repite la primera: la flash podría ser menor")
    return out


def our_zone(d, start=ZONE, end=SIZE):
    """Donde guardará nuestro firmware: solo se dice si hay algo, no qué."""
    used = [a for a in range(start, end, 4096) if d[a:a + 4096].count(0xFF) != 4096]
    if not used: return f"zona 0x{start:06X}-0x{end - 1:06X}: VACÍA"
    return (f"zona 0x{start:06X}-0x{end - 1:06X}: CON DATOS en {len(used)} de {(end - start) // 4096} sectores ("
            + ", ".join(f"0x{a:06X}" for a in used[:8]) + ("…)" if len(used) > 8 else ")"))


def examine(folder, report=None):
    """Devuelve (vale, líneas)."""
    folder = Path(folder)
    names = ["copia-1.bin", "copia-2.bin"]
    try:
        a, b = ((folder / n).read_bytes() for n in names)
        m = json.loads((folder / "manifiesto.json").read_text(encoding="utf-8"))
        saved = [m["archivos"][n] for n in names]
    except (OSError, ValueError, KeyError, TypeError) as e:
        return False, [f"copia incompleta: {type(e).__name__}: {e}"]
    lines, ok = [], True
    for n, d, s in zip(names, (a, b), saved):
        if sha(d) != s:
            ok = False; lines.append(f"{n}: DAÑADA, ha cambiado desde que se guardó")
        for p in problems(d):
            ok = False; lines.append(f"{n}: {p}")
    if ok:
        diff = differences(a, b)
        if a[:CAL] != b[:CAL]:
            ok = False; lines.append("la CALIBRACIÓN difiere entre las dos lecturas: repetir la copia")
        elif diff:
            ok = False
            shown = ", ".join(f"0x{n * BLOCK:06X}" for n in diff[:8]) + ("…" if len(diff) > 8 else "")
            lines.append(f"{len(diff)} bloques difieren ({shown}). La calibración sí coincide. "
                         "Puede que la radio guardara algo entre ambas: repetir sin tocarla")
        else:
            lines.append("las dos lecturas son idénticas")
        lines.append(f"sha256 = {sha(a)}")
        crc = f"{zlib.crc32(a[:CAL]):08X}"
        lines.append(f"calibracion_crc32 = {crc}")
        lines += [our_zone(a, DATA, DATA_END), our_zone(a)]
        if report is not None:
            found = re.search(r"^calibracion_crc32=([0-9A-F]{8})\s*$", report, re.M)
            same = bool(found) and found[1] == crc
            ok &= same
            lines.append("la calibración coincide con el informe del diagnóstico" if same else
                         "la calibración NO coincide con el informe" if found else "el informe no trae calibracion_crc32")
    return ok, lines


def copy(make_port, folder, gap=0.02, show=True, wait=1.0, sigue=False):
    folder = Path(folder)
    try:
        folder.mkdir(mode=0o700, parents=True)
    except FileExistsError:
        if not folder.is_dir(): raise CopyError(f"{folder} no es una carpeta")
        hay = {p.name for p in folder.iterdir()}
        if hay and not sigue:
            raise CopyError(f"{folder} no está vacía; usa una carpeta nueva, o --sigue para acabar una copia cortada")
        if hay - {"copia-1.bin", "copia-1.bin.incompleta", "copia-2.bin.incompleta"}:
            raise CopyError(f"{folder}: con --sigue solo se acaba una copia a medias, y esta no lo es ({', '.join(sorted(hay))})")
    retries = []
    for i in (1, 2):                                # dos lecturas separadas, cerrando el puerto entre ellas
        if (folder / f"copia-{i}.bin").exists(): retries.append(0); continue
        retries.append(one_pass(make_port, folder / f"copia-{i}.bin", f"lectura {i} de 2", gap, show, sigue))
        time.sleep(wait)
    data = {n: (folder / n).read_bytes() for n in ("copia-1.bin", "copia-2.bin")}
    manifest = {"formato": 1, "fecha_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
                "bytes": SIZE, "reintentos": retries, "archivos": {n: sha(d) for n, d in data.items()}}
    with private_file(folder / "manifiesto.json") as f:
        f.write(json.dumps(manifest, indent=1).encode())
    return examine(folder)


APP, APP_SIZE = 0x08002800, 251904      # la aplicación: 246 bloques de 1 KB tras el cargador de Radtel


def radtel(exe, out):
    """El actualizador oficial de Radtel (RT-880 Upgrade Vx.exe, .NET) lleva el firmware como texto Intel HEX entre
    sus cadenas (UTF-16). Se saca sin ejecutarlo y se rellena con ceros hasta los 246 bloques, como la carga el
    actualizador: así da la misma imagen que las de nicsure. Solo lee el .exe."""
    try: d = Path(exe).read_bytes()
    except OSError as e:
        if getattr(e, "errno", 0) == 22 or getattr(e, "winerror", 0) == 225:    # Windows: el antivirus no deja abrirlo
            raise CopyError(f"{exe}: Windows no deja leerlo (suele ser el antivirus, que lo ha bloqueado). Pasa el .zip de Radtel tal cual, sin descomprimir")
        raise
    if d[:2] == b"PK":      # el .zip que da Radtel: el .exe se lee de dentro, sin sacarlo al disco
        import io, zipfile
        with zipfile.ZipFile(io.BytesIO(d)) as z:
            n = [x for x in z.namelist() if x.lower().endswith(".exe")]
            if len(n) != 1: raise CopyError(f"{exe}: el .zip no lleva un solo .exe ({len(n)})")
            d = z.read(n[0]); print(f"{exe}: {n[0]}")
    k = d.find(":02000004".encode("utf-16-le"))
    if k < 0: raise CopyError(f"{exe}: no lleva firmware en Intel HEX (¿es el actualizador de Radtel?)")
    t = []
    while k + 1 < len(d) and chr(d[k] | d[k + 1] << 8) in ":0123456789ABCDEFabcdef": t.append(chr(d[k])); k += 2
    mem, base, end = {}, 0, False
    for r in "".join(t).split(":")[1:]:
        try: b = bytes.fromhex(r)
        except ValueError: raise CopyError("Intel HEX mal formado")
        if len(b) < 5 or len(b) != b[0] + 5 or sum(b) & 255: raise CopyError("Intel HEX con una suma o un largo que no cuadra")
        ad, ty, dat = b[1] << 8 | b[2], b[3], b[4:-1]
        if ty == 4: base = (dat[0] << 8 | dat[1]) << 16
        elif ty == 0: mem.update((base + ad + j, x) for j, x in enumerate(dat))
        elif ty == 1: end = True; break
    if not end or not mem: raise CopyError("Intel HEX sin final o vacío")
    lo, hi = min(mem), max(mem) + 1
    if lo != APP or hi - lo > APP_SIZE: raise CopyError(f"la imagen va de 0x{lo:08X} a 0x{hi:08X}: no es la aplicación de la RT-880")
    img = bytes(mem.get(a, 0) for a in range(lo, hi)) + bytes(APP_SIZE - (hi - lo))
    Path(out).write_bytes(img)
    print(f"{out}: {hi - lo} bytes de firmware, rellenos con ceros hasta {APP_SIZE}")
    return image(out)


def image(path):
    d = Path(path).read_bytes()
    h = sha(d)
    print("sha256 =", h)
    if h in FACTORY:
        print("imagen de fábrica conocida:", FACTORY[h])
        return True
    print(f"NO es ninguna de las imágenes conocidas ({len(d)} bytes). No la cargues sin saber de dónde viene.")
    return False


def verdict(result):
    ok, lines = result
    print("\n".join(lines))
    print("COPIA VÁLIDA" if ok else "COPIA NO VÁLIDA")
    return ok


def main():
    if hasattr(sys.stdout, "reconfigure"): sys.stdout.reconfigure(errors="replace")
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="c", required=True)
    sub.add_parser("puertos")
    a = sub.add_parser("leer"); a.add_argument("puerto"); a.add_argument("carpeta"); a.add_argument("--sigue", action="store_true")
    a = sub.add_parser("comprobar"); a.add_argument("carpeta"); a.add_argument("--informe")
    a = sub.add_parser("imagen"); a.add_argument("archivo")
    a = sub.add_parser("radtel"); a.add_argument("exe", metavar="zip_o_exe"); a.add_argument("salida")
    o = p.parse_args()
    try:
        if o.c == "puertos":
            try: from serial.tools import list_ports
            except ImportError: raise CopyError("falta pyserial: pip install pyserial")
            found = [f"{q.device}  {q.description}" for q in list_ports.comports()]
            print("\n".join(found) or "no hay ningún puerto serie")
            ok = bool(found)
        elif o.c == "leer":
            print("Radio encendida normal, SIN PTT, y sin tocarla hasta el final (unos 15 minutos).")
            try: ok = verdict(copy(lambda: serial_port(o.puerto), o.carpeta, sigue=o.sigue))
            except CopyError as e:
                if any(Path(o.carpeta).glob("*.incompleta")):
                    raise CopyError(f"{e}\n\nLo leído se queda. Apaga la radio, quita la batería 10 s, enciéndela normal y sigue donde se quedó:\n"
                                    f"  py tools\\rt880_copia.py leer {o.puerto} {o.carpeta} --sigue")
                raise
            if ok: print("Contiene tus canales y ajustes: guárdala en dos sitios distintos y no la publiques.")
        elif o.c == "comprobar":
            ok = verdict(examine(o.carpeta, Path(o.informe).read_text(encoding="ascii", errors="replace") if o.informe else None))
        elif o.c == "radtel":
            ok = radtel(o.exe, o.salida)
        else:
            ok = image(o.archivo)
    except KeyboardInterrupt:
        print("\ncancelado; lo leído queda en un archivo .incompleta que no sirve como copia"); ok = False
    except (CopyError, OSError) as e:
        print(f"\nERROR: {e}"); ok = False
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
