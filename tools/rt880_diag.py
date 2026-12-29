#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Lee el diagnóstico de la RT-880G por el cable y analiza las capturas de PA5.

  rt880_diag.py informe PUERTO -o informe.txt        informe completo (necesita pyserial)
  rt880_diag.py orden PUERTO "F145500000" P0 -o tono.txt
  rt880_diag.py pa5 tono.txt [--tono 1000] [--wav tono.wav]

No carga firmware ni escribe en la radio: solo envía órdenes de texto al diagnóstico."""
import argparse, cmath, math, re, struct, sys, time, wave, zlib

RATE = 8000


def parse_pa5(text):
    """Devuelve la última captura completa; error si falta algo o la suma no cuadra."""
    found = None
    for block in text.split("pa5_modo=")[1:]:
        rows = {int(a, 16): d for a, d in re.findall(r"^pa5:([0-9A-F]{3}):([0-9A-F]{96})\s*$", block, re.M)}
        crc = re.search(r"^pa5_crc32=([0-9A-F]{8})", block, re.M)
        data = [int(rows[i][k:k + 3], 16) for i in range(0, 2048, 32) if i in rows for k in range(0, 96, 3)]
        if len(data) == 2048 and crc and zlib.crc32(struct.pack("<2048H", *data)) == int(crc[1], 16):
            found = data
    if not found:
        raise ValueError("no hay ninguna captura de PA5 completa y con la suma correcta")
    return found


def tone(x, f):
    """Amplitud del seno de frecuencia f, con ventana de Hann."""
    n = len(x); acc = 0; step = cmath.exp(-2j * math.pi * f / RATE); p = 1
    for i, v in enumerate(x):
        acc += v * (0.5 - 0.5 * math.cos(2 * math.pi * i / n)) * p
        p *= step
    return 4 * abs(acc) / n


def analyse(v, want):
    n = len(v); mean = sum(v) / n; x = [a - mean for a in v]
    rms = math.sqrt(sum(a * a for a in x) / n)
    r = {"media": mean, "min": min(v), "max": max(v), "rms": rms, "recortadas": sum(a <= 4 or a >= 4091 for a in v)}
    if want:
        # el oscilador interno puede ir desviado hasta un 2,5 %
        f = max((want * (1 + k / 1000) for k in range(-30, 31, 2)), key=lambda q: tone(x, q))
        f = max((f + k / 4 for k in range(-8, 9)), key=lambda q: tone(x, q))
        a = tone(x, f); rest = max(rms * rms - a * a / 2, 1e-9)
        r.update(tono_hz=f, tono_rms=a / math.sqrt(2), sinad_db=10 * math.log10(max(rms * rms, 1e-9) / rest))
    return r


def verdict(r):
    if r["recortadas"] > 20:
        return "RECORTE: la señal choca con 0 o con el máximo; repetir con P1 y P2 y comparar la media"
    if "tono_hz" not in r:
        return "sin tono indicado: comparar el valor rms con el de la captura en silencio"
    if r["tono_rms"] >= 20 and r["sinad_db"] >= 12:
        return "PA5 RECIBE EL AUDIO con calidad útil"
    if r["tono_rms"] >= 3 and r["sinad_db"] >= 3:
        return "PA5 recibe algo del audio, pero débil o sucio"
    return "no se ve el tono en PA5"


def listen(port, seconds):
    """Solo escucha: lo que la radio escriba al arrancar (la emisora dice su versión y el reloj). Lanzar con la radio
    apagada y encenderla después."""
    try:
        import serial
    except ImportError:
        sys.exit("falta pyserial: pip install pyserial")
    s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.5
    s.dtr, s.rts = True, False
    s.open(); s.reset_input_buffer()
    print(f"escuchando {port} durante {seconds} s: enciende ahora la radio (Ctrl+C para salir)", flush=True)
    t0 = time.monotonic(); line = b""
    while time.monotonic() - t0 < seconds:
        for b in s.read(256):
            if b in (10, 13):
                if line.strip(b"\xff\x00 "): print(line.decode("ascii", "replace"), flush=True)
                line = b""
            else: line += bytes([b])
    if line.strip(b"\xff\x00 "): print(line.decode("ascii", "replace"))


def talk(port, orders, out):
    try:
        import serial
    except ImportError:
        sys.exit("falta pyserial: pip install pyserial")
    s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.5
    s.dtr, s.rts = True, False            # como el actualizador de Radtel y rt880_copia: DTR alto, RTS bajo
    s.open(); s.reset_input_buffer()
    text = ""
    for o in orders:
        s.write(o.encode("ascii") + b"\n")
        limit = {"H": 1800, "K": 60}.get(o[:1], 90)
        got = b""; t0 = time.monotonic(); aviso = 10
        while b"LISTO\r\n" not in got:
            got += s.read(4096)
            t = time.monotonic() - t0
            if t > aviso:
                print(f"  ({int(t)} s, {len(got)} bytes recibidos{': ' + repr(got[-60:]) if got else ''})", flush=True); aviso += 10
            if t > limit:
                sys.exit(f"sin respuesta a {o!r}; recibido: {got[-200:]!r}\n"
                         "¿Está cargado el diagnóstico? Con la 1.16 de fábrica la radio no contesta a estas órdenes: "
                         "cárgalo con rt880_carga.py y vuelve a probar.")
        part = got.decode("ascii", "replace"); text += f"# > {o}\r\n" + part
        print("\n".join(l for l in part.splitlines() if not l.startswith("pa5:")))
    if out:
        open(out, "w", encoding="ascii", errors="replace", newline="").write(text)


def selftest():
    def sheet(v, crc=None):
        raw = struct.pack("<2048H", *v)
        return "pa5_modo=0\r\n" + "".join("pa5:%03X:%s\r\n" % (i, "".join("%03X" % a for a in v[i:i + 32])) for i in range(0, 2048, 32)) \
            + "pa5_crc32=%08X\r\n" % (zlib.crc32(raw) if crc is None else crc)
    sig = lambda f, a, dc=2048: [min(4095, max(0, round(dc + a * math.sin(2 * math.pi * f * i / RATE)))) for i in range(2048)]
    for f in (300, 1000, 2500):
        for err in (-.025, 0, .025):
            r = analyse(parse_pa5(sheet(sig(f * (1 + err), 400))), f)
            assert abs(r["tono_hz"] - f * (1 + err)) < 2 and abs(r["tono_rms"] - 282.8) < 3 and "RECIBE EL AUDIO" in verdict(r), (f, err, r)
    assert "no se ve" in verdict(analyse(sig(1000, 0), 1000))
    assert "no se ve" in verdict(analyse(sig(2000, 400), 1000))
    assert "RECORTE" in verdict(analyse(sig(1000, 400, 50), 1000))
    good = sheet(sig(1000, 400))
    for bad in ("", good.replace("pa5:040", "pa5:04X"), sheet(sig(1000, 400), 1), good[:len(good) // 2]):
        try: parse_pa5(bad)
        except ValueError: continue
        raise AssertionError("captura dañada aceptada")
    print("rt880_diag: autoprueba correcta")


def main():
    if sys.argv[1:] == ["--autoprueba"]:
        return selftest()
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="c", required=True)
    a = sub.add_parser("informe"); a.add_argument("puerto"); a.add_argument("-o", dest="out")
    a = sub.add_parser("orden"); a.add_argument("puerto"); a.add_argument("ordenes", nargs="+"); a.add_argument("-o", dest="out")
    a = sub.add_parser("escucha"); a.add_argument("puerto"); a.add_argument("-s", dest="segundos", type=int, default=30)
    a = sub.add_parser("pa5"); a.add_argument("archivo"); a.add_argument("--tono", type=float); a.add_argument("--wav")
    o = p.parse_args()
    if o.c == "informe": return talk(o.puerto, ["I"], o.out)
    if o.c == "orden": return talk(o.puerto, o.ordenes, o.out)
    if o.c == "escucha": return listen(o.puerto, o.segundos)
    try: v = parse_pa5(open(o.archivo, encoding="ascii", errors="replace").read())
    except FileNotFoundError: sys.exit(f"no existe {o.archivo}: la captura con «orden ... -o {o.archivo}» no llegó a guardarse")
    except ValueError as e: sys.exit(str(e))
    r = analyse(v, o.tono)
    for k, x in r.items(): print(f"{k}={x:.1f}" if isinstance(x, float) else f"{k}={x}")
    print("resultado:", verdict(r))
    if o.wav:
        with wave.open(o.wav, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
            w.writeframes(struct.pack("<2048h", *(max(-32768, min(32767, round((a - r["media"]) * 8))) for a in v)))


if __name__ == "__main__":
    main()
