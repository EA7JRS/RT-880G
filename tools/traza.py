# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Traza del receptor de la RT-880G y de la DM-32 con WAVE-X+, una radio o las dos a la vez.

  py tools\\traza.py COM3                 una radio, hasta Ctrl+C
  py tools\\traza.py COM3 COM5 -s 120     dos radios a la vez, 120 segundos
  py tools\\traza.py --lee traza.txt      el resumen de una traza guardada
  py tools\\traza.py --autoprueba

Mientras escucha, escribe una nota y pulsa Intro («con Flamingo», «sin antena»): empieza un tramo nuevo. Al acabar sale
un resumen por tramo, radio, modo y frecuencia. Todo queda guardado en traza-FECHA-HORA.txt, para mandarlo tal cual.

RT-880G: basta con encenderla. DM-32: Settings > Scan & more > Cable = Debug log (desde la 2.1.44, también el GPS cada 5 s).
Este archivo es el mismo en EA7JRS/RT-880G y en EA7JRS/wavexplus: se cambia en los dos."""
import argparse, re, statistics, sys, threading, time

MODOS = ("fm", "am", "ssb", "usb", "lsb", "cw", "rx", "bc")
CLAVES = {"dbm": "dbm", "noise": "noise", "ruido": "noise", "glitch": "glitch", "snr": "snr", "quiet": "quiet", "suelo": "quiet",
          "gain": "gain", "gan": "gain", "af": "af", "sq": "sq", "sql": "sq"}
VACIO = 60          # ruido de un canal vacío: de 60 para arriba (RT-880G, 2026-12-31); la DM-32, de 43 a 63


def lee(linea):
    """Una línea de la traza -> diccionario, o None. Vale la de ahora, y las de antes de cada radio."""
    t = re.sub(r"^\s*\[\s*[\d.]+\]\s*", "", linea.strip()).split()
    if len(t) < 4: return None
    if t[0] == "sinad":
        m = re.match(r"sinad (\d+\.\d+)\s+(-?\d+\.\d) dB\s+psof (-?\d+\.\d) dB", " ".join(t))
        return {"modo": "sinad", "mhz": float(m[1]), "sinad": float(m[2]), "psof": float(m[3])} if m else None
    if t[0] == "gps":      # DM-32 desde la 2.1.44: gps fix 3D used 9 view 14 snr 38 hdop 0.9 age 0 nmea 1234 ant ok
        m = re.match(r"gps fix (no|2D|3D) used (\d+) view (\d+) snr (\d+) hdop (\d+\.\d) age (\d+) nmea (\d+) ant (\S+)", " ".join(t))
        return {"modo": "gps", "mhz": 0.0, "fix": m[1], "used": int(m[2]), "view": int(m[3]), "snr": int(m[4]), "hdop": float(m[5]),
                "age": int(m[6]), "nmea": int(m[7]), "ant": m[8]} if m else None
    if t[0] not in MODOS: return None
    try: f = float(t[1])
    except ValueError: return None
    d = {"modo": "fm" if t[0] == "rx" else t[0], "mhz": f / 1000 if t[2:3] == ["kHz"] else f}
    for k, v in zip(t[2:], t[3:]):
        c = CLAVES.get(k.lower())
        if c and re.fullmatch(r"-?\d+", v): d[c] = int(v)
        if k == "ident" and v != "-": d["ident"] = v
    d["abierto"] = any(x in ("open", "abierto") for x in t)
    return d if "dbm" in d else None


def resumen(filas):
    """filas: (nota, radio, dato). Una línea por tramo, radio, modo y frecuencia."""
    grupos = {}
    for nota, radio, d in filas: grupos.setdefault((nota, radio, d["modo"], round(d["mhz"], 4)), []).append(d)
    out = []
    for (nota, radio, modo, mhz), g in grupos.items():
        cab = f"{nota or '(sin nota)':<22.22} {radio:<8} {modo:<5} {mhz:10.4f}  {len(g):>4} s"
        if modo == "sinad":
            out.append(cab + f"  SINAD {statistics.median(x['sinad'] for x in g):.1f} dB, psofométrico {statistics.median(x['psof'] for x in g):.1f} dB")
            continue
        if modo == "gps":
            def med(k): v = [x[k] for x in g]; return f"{statistics.median(v):.0f} ({min(v)} a {max(v)})"
            h = [x["hdop"] for x in g if x["hdop"] > 0]
            s = f"{nota or '(sin nota)':<22.22} {radio:<8} gps   {len(g):>4} medidas  fix {100 * sum(x['fix'] != 'no' for x in g) // len(g)} % (3D {100 * sum(x['fix'] == '3D' for x in g) // len(g)} %)"
            s += f"  usados {med('used')}  vistos {med('view')}  señal {med('snr')} dB-Hz" + (f"  hdop {statistics.median(h):.1f}" if h else "")
            s += "  antena " + ", ".join(sorted({x["ant"] for x in g}))
            if g[-1]["nmea"] == g[0]["nmea"] and len(g) > 1: s += "  -> el módulo no manda nada"
            elif statistics.median(x["snr"] for x in g) < 25: s += "  -> señal floja (cielo tapado o antena)"
            out.append(s); continue
        def tres(k):
            v = [x[k] for x in g if k in x]
            return f"{statistics.median(v):.0f} ({min(v)} a {max(v)})" if v else "-"
        s = cab + f"  dBm {tres('dbm')}  ruido {tres('noise')}"
        if any(x.get("snr") for x in g): s += f"  snr {tres('snr')}"
        if any(x.get("gain") for x in g): s += f"  gan {tres('gain')}"
        if any("af" in x for x in g): s += f"  audio {tres('af')}"
        if modo != "bc": s += f"  abierto {100 * sum(x['abierto'] for x in g) // len(g)} %"
        ids = sorted({x["ident"] for x in g if "ident" in x})
        if ids: s += "  ident " + ", ".join(ids)
        r = [x["noise"] for x in g if "noise" in x]
        if r and modo != "bc": s += "  -> " + ("canal vacío" if statistics.median(r) >= (43 if radio == "DM-32" else VACIO) else "señal floja" if statistics.median(r) >= (30 if radio == "DM-32" else 35) else "señal clara")
        out.append(s)
    return out


class Radio(threading.Thread):
    def __init__(self, puerto, di):
        super().__init__(daemon=True); self.puerto, self.di, self.nombre, self.para = puerto, di, puerto, False
    def run(self):
        import serial
        s = None; linea = b""; aviso = False
        while not self.para:
            if s is None:
                s = serial.Serial(); s.port, s.baudrate, s.timeout = self.puerto, 115200, 0.3
                s.dtr, s.rts = True, False
                try: s.open(); s.reset_input_buffer()
                except (serial.SerialException, OSError):
                    s = None
                    if not aviso: self.di(self, f"(no encuentro {self.puerto} o lo usa otro programa; sigo esperando)", False)
                    aviso = True; time.sleep(0.5); continue
                aviso = False; self.di(self, f"(escuchando {self.puerto})", False)
            try: got = s.read(256)
            except (serial.SerialException, OSError):
                try: s.close()
                except Exception: pass
                s = None; linea = b""; self.di(self, "(el puerto se ha caído)", False); continue
            for b in got:
                if b in (10, 13):
                    if linea.strip(b"\xff\x00 "): self.di(self, linea.decode("ascii", "replace").strip("\x00 "), True)
                    linea = b""
                elif len(linea) < 300: linea += bytes([b])
        if s: s.close()


def lee_archivo(ruta):
    filas = []; nota = ""
    for l in open(ruta, encoding="utf-8", errors="replace"):
        l = l.rstrip("\n")
        if l.startswith("# nota: "): nota = l[8:]; continue
        m = re.match(r"\d\d:\d\d:\d\d (\S+) +\| (.*)", l)
        d = lee(m[2] if m else l)
        if d: filas.append((nota, m[1] if m else "-", d))
    return filas


def escucha(puertos, segundos, salida):
    try: import serial  # noqa: F401
    except ImportError: sys.exit("falta pyserial: py -m pip install pyserial")
    ruta = salida or time.strftime("traza-%Y%m%d-%H%M%S.txt")
    f = open(ruta, "w", encoding="utf-8"); cerrojo = threading.Lock(); filas = []; nota = [""]
    def di(radio, texto, suya):
        with cerrojo:
            if suya and radio.nombre == radio.puerto:
                if "RT-880G" in texto: radio.nombre = "RT-880G"
                elif re.match(r"\[\s*\d+\.\d{3}\] ", texto): radio.nombre = "DM-32"
            l = f"{time.strftime('%H:%M:%S')} {radio.nombre:<8} | {texto}"
            print(l, flush=True); f.write(l + "\n"); f.flush()
            d = lee(texto) if suya else None
            if d: filas.append((nota[0], radio, d))
    def notas():
        for l in sys.stdin:
            if l.strip():
                with cerrojo: nota[0] = l.strip(); f.write(f"# nota: {nota[0]}\n"); f.flush(); print(f"--- {nota[0]} ---", flush=True)
    rs = [Radio(p, di) for p in puertos]
    threading.Thread(target=notas, daemon=True).start()
    print("Escribe una nota y pulsa Intro para empezar un tramo; Ctrl+C para acabar.", flush=True)
    for r in rs: r.start()
    try:
        t0 = time.monotonic()
        while not segundos or time.monotonic() - t0 < segundos: time.sleep(0.2)
    except KeyboardInterrupt: pass
    for r in rs: r.para = True
    for r in rs: r.join(2)
    with cerrojo:
        s = resumen([(n, r.nombre, d) for n, r, d in filas])
        print("\nRESUMEN (valor central, y entre qué valores)"); f.write("\n")
        for l in s or ["sin medidas: ¿está la DM-32 en Cable = Debug log, o la RT-880G encendida?"]: print(l); f.write("# " + l + "\n")
        f.close()
    print(f"\nGuardado en {ruta}")


def autoprueba():
    import os, tempfile, types
    a = lee("am 125.000000 dBm -67 noise 17 glitch 0 snr 20 quiet 0 gain -34 sq 4 open")
    assert a == {"modo": "am", "mhz": 125.0, "dbm": -67, "noise": 17, "glitch": 0, "snr": 20, "quiet": 0, "gain": -34, "sq": 4, "abierto": True}, a
    b = lee("[    12.345] am 113.100000 dBm -90 noise 61 glitch 9 snr 3 quiet 0 gain 0 sq 4 shut ident JRZ")
    assert b["ident"] == "JRZ" and not b["abierto"] and b["mhz"] == 113.1 and "af" not in b
    f = lee("am 125.650000 dBm -80 noise 22 glitch 0 snr 9 quiet 0 gain -12 af 310 sq 4 open")       # RT-880G desde la 0.0.5: el audio de PA5
    assert f["af"] == 310 and f["gain"] == -12 and f["sq"] == 4 and f["abierto"]
    assert "audio 310 (310 a 310)" in resumen([("", "RT-880G", f)])[0] and "audio" not in resumen([("", "DM-32", b)])[0]
    c = lee("am 125000 kHz  dBm -59  ruido 69  glitch 36  suelo 0  gan -87  sql 0  abierto")       # RT-880G hasta la #464
    assert c["noise"] == 69 and c["gain"] == -87 and c["mhz"] == 125.0 and c["abierto"]
    d = lee("[   3.000] rx 145.500000 dBm -112 noise 60 snr 3 quiet -115 sq 4 shut")                # WAVE-X+ hasta la 2.1.38
    assert d["modo"] == "fm" and d["quiet"] == -115
    e = lee("sinad 145.500000 12.3 dB  psof 15.1 dB  dBm -118 rms 2210"); assert e["sinad"] == 12.3 and e["psof"] == 15.1
    g1 = lee("[   20.000] gps fix 3D used 9 view 14 snr 38 hdop 0.9 age 0 nmea 1234 ant ok"); g2 = lee("gps fix no used 0 view 3 snr 18 hdop 0.0 age 40 nmea 1300 ant -")
    assert g1["fix"] == "3D" and g1["used"] == 9 and g1["hdop"] == 0.9 and g2["fix"] == "no" and lee("gps fix 3D used x") is None
    sg = resumen([("cielo", "DM-32", g1), ("cielo", "DM-32", g2)]); assert len(sg) == 1 and "fix 50 % (3D 50 %)" in sg[0] and "hdop 0.9" in sg[0] and "antena -, ok" in sg[0], sg
    for x in ("", "GPS: contesta (RT-880G)", "sinad 145.500000 no 1 kHz tone (rms 20)", "fm", "am x dBm 3 4", "HICK con el GPS: error ppm 420"): assert lee(x) is None, x
    v = lee("fm 145.500000 dBm -153 noise 53 glitch 31 snr 0 quiet -154 gain 0 sq 0 open")      # DM-32 sin antena (2027-01-01): su canal vacío da 43 a 63
    assert "canal vacío" in resumen([("", "DM-32", v)])[0] and "señal floja" in resumen([("", "RT-880G", v)])[0]
    s = resumen([("sin filtro", "RT-880G", a)] * 3 + [("con Flamingo", "DM-32", b)] * 2 + [("", "DM-32", e)])
    assert len(s) == 3 and "señal clara" in s[0] and "abierto 100 %" in s[0] and "canal vacío" in s[1] and "ident JRZ" in s[1] and "SINAD 12.3" in s[2], s
    # dos radios a la vez, con un puerto que se cae y vuelve
    guion = {"COM3": [None, b"RT-880G emisora\r\nam 125.0 dBm -67 noise 17 sq 4 op", b"en\r\n", OSError(), None, b"am 125.0 dBm -99 noise 66 sq 4 shut\r\n"],
             "COM5": [OSError(), None, b"[     1.000] am 125.000000 dBm -70 noise 20 sq 4 open\r\n"]}
    class Puerto:
        def _s(self):
            g = guion[self.port]
            if not g: time.sleep(0.02); return b""
            v = g.pop(0)
            if isinstance(v, Exception): raise v
            return v
        def open(self): self._s()
        def read(self, n): return self._s()
        def reset_input_buffer(self): pass
        def close(self): pass
    viejo = sys.modules.get("serial"), sys.stdin, sys.stdout
    sys.modules["serial"] = types.SimpleNamespace(Serial=Puerto, SerialException=OSError)
    ruta = os.path.join(tempfile.mkdtemp(), "t.txt")
    try:
        sys.stdin = iter(["prueba\n"]); sys.stdout = open(os.devnull, "w"); escucha(["COM3", "COM5"], 2.5, ruta)
    finally:
        sys.stdin, sys.stdout = viejo[1], viejo[2]
        if viejo[0]: sys.modules["serial"] = viejo[0]
        else: del sys.modules["serial"]
    filas = lee_archivo(ruta)
    assert sorted((r, d["dbm"]) for _, r, d in filas) == [("DM-32", -70), ("RT-880G", -99), ("RT-880G", -67)], filas
    print("traza: autoprueba correcta")


def main():
    for x in (sys.stdout, sys.stderr):
        if hasattr(x, "reconfigure"): x.reconfigure(errors="replace")
    if sys.argv[1:] == ["--autoprueba"]: return autoprueba()
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("puertos", nargs="*"); p.add_argument("-s", dest="segundos", type=float, default=0)
    p.add_argument("-o", dest="salida"); p.add_argument("--lee")
    o = p.parse_args()
    if o.lee: print("\n".join(resumen(lee_archivo(o.lee)) or ["sin medidas"])); return
    if not o.puertos: p.error("di el puerto: py tools\\traza.py COM3")
    escucha(o.puertos, o.segundos, o.salida)


if __name__ == "__main__":
    main()
