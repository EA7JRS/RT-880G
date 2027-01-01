# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Cuenta las estaciones APRS que oye la RT-880G por el cable: cuántas tramas de cada una, en AX.25, FX.25 o IL2P, cuáles
hubo que corregir, con qué nivel y a qué distancia. Para pruebas de sensibilidad y alcance.

  py tools\\aprs_oidas.py COM3              hasta Ctrl+C
  py tools\\aprs_oidas.py COM3 -s 28800     ocho horas
  py tools\\aprs_oidas.py --lee oidas.txt   el resumen de una escucha guardada
  py tools\\aprs_oidas.py --autoprueba

La radio, en modo APRS y encendida. Mientras escucha, escribe una nota y pulsa Intro («antena larga», «con 20 dB»):
empieza un tramo nuevo, con su propia cuenta. Todo queda guardado en oidas-FECHA-HORA.txt.

clean: llegó entera. bits: la sacó el procesador cambiando sus bits dudosos. fec: la arregló el Reed-Solomon de FX.25 o de
IL2P. La distancia pide posición del GPS en la radio y que la estación haya dado la suya."""
import argparse, os, re, statistics, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

LINEA = re.compile(r"aprs (\d+\.\d+) (\S+) (ax25|fx25|il2p|\?) (clean|bits|fec|\?) dBm (-?\d+) km (-|\d+\.\d) via (\S+)$")
FORMAS, COMOS = ("ax25", "fx25", "il2p"), ("clean", "bits", "fec")
NOMBRE = {"ax25": "AX.25", "fx25": "FX.25", "il2p": "IL2P"}


def lee(linea):
    m = LINEA.search(linea.strip())
    if not m: return None
    return {"mhz": float(m[1]), "de": m[2], "forma": m[3], "como": m[4], "dbm": int(m[5]), "km": None if m[6] == "-" else float(m[6]), "via": "" if m[7] == "-" else m[7]}


def resumen(filas):
    """filas: (nota, dato). Por tramo: el total por forma, y una línea por estación, primero la más lejana."""
    tramos = {}
    for nota, d in filas: tramos.setdefault(nota, []).append(d)
    out = []
    for nota, g in tramos.items():
        est = {}
        for d in g: est.setdefault(d["de"], []).append(d)
        out.append(f"=== {nota or '(sin nota)'}: {len(g)} tramas de {len(est)} estaciones")
        out.append(f"{'':<8} {'tramas':>6} {'estac.':>6} {'enteras':>8} {'por bits':>8} {'por FEC':>8}")
        for f in FORMAS:
            x = [d for d in g if d["forma"] == f]
            if x: out.append(f"{NOMBRE[f]:<8} {len(x):>6} {len({d['de'] for d in x}):>6} " + " ".join(f"{sum(d['como'] == c for d in x):>8}" for c in COMOS))
        dudosas = sum(d["forma"] == "?" for d in g)
        if dudosas: out.append(f"{'sin saber':<8} {dudosas:>6}")
        out.append(f"{'estación':<10} {'tramas':>6} {'AX.25':>6} {'FX.25':>6} {'IL2P':>6} {'corr.':>6} {'directa':>8} {'dBm central':>12} {'dBm mín':>8} {'km':>7}")
        km = lambda v: max((d["km"] for d in v if d["km"] is not None), default=None)
        for de, v in sorted(est.items(), key=lambda e: (-(km(e[1]) if km(e[1]) is not None else -1), -len(e[1]), e[0])):
            dir_ = [d for d in v if not d["via"]]
            # el nivel solo dice algo de la estación si se oyó directa: por un digipeater es el del digipeater
            n = [d["dbm"] for d in dir_]
            out.append(f"{de:<10} {len(v):>6} " + " ".join(f"{sum(d['forma'] == f for d in v):>6}" for f in FORMAS)
                       + f" {sum(d['como'] in ('bits', 'fec') for d in v):>6} {len(dir_):>8} {f'{statistics.median(n):.0f}' if n else '-':>12} {min(n) if n else '-':>8} {f'{km(v):.1f}' if km(v) is not None else '-':>7}")
        lejos = [d for d in g if not d["via"] and d["km"] is not None]
        if lejos:
            m = max(lejos, key=lambda d: d["km"]); out.append(f"La más lejana oída directa: {m['de']}, {m['km']:.1f} km, {m['dbm']} dBm, {NOMBRE.get(m['forma'], '?')}")
        out.append("")
    return out


def lee_archivo(ruta):
    filas = []; nota = ""
    for l in open(ruta, encoding="utf-8", errors="replace"):
        if l.startswith("# nota: "): nota = l[8:].strip(); continue
        if l.startswith("#"): continue
        d = lee(l)
        if d: filas.append((nota, d))
    return filas


def escucha(puerto, segundos, salida):
    try: import serial  # noqa: F401
    except ImportError: sys.exit("falta pyserial: py -m pip install pyserial")
    from traza import Radio
    ruta = salida or time.strftime("oidas-%Y%m%d-%H%M%S.txt")
    f = open(ruta, "w", encoding="utf-8"); cerrojo = threading.Lock(); filas = []; nota = [""]
    def di(radio, texto, suya):
        with cerrojo:
            d = lee(texto) if suya else None
            f.write(f"{time.strftime('%H:%M:%S')} {radio.nombre:<8} | {texto}\n"); f.flush()       # todo al archivo; a la pantalla, lo del APRS
            if d:
                filas.append((nota[0], d)); suyas = [x for n, x in filas if n == nota[0]]
                print(f"{time.strftime('%H:%M:%S')}  {d['de']:<10} {NOMBRE.get(d['forma'], '?'):<6} {d['como']:<6} {d['dbm']:>5} dBm  {'%.1f km' % d['km'] if d['km'] is not None else '-':>9}  {'directa' if not d['via'] else 'por ' + d['via']:<14}  ({len(suyas)} tramas, {len({x['de'] for x in suyas})} estaciones)", flush=True)
            elif not suya or not re.match(r"(fm|am|lsb|usb|cw|bc) ", texto): print(texto, flush=True)
    def notas():
        for l in sys.stdin:
            if l.strip():
                with cerrojo: nota[0] = l.strip(); f.write(f"# nota: {nota[0]}\n"); f.flush(); print(f"--- {nota[0]} ---", flush=True)
    r = Radio(puerto, di)
    threading.Thread(target=notas, daemon=True).start()
    print("Escribe una nota y pulsa Intro para empezar un tramo; Ctrl+C para acabar.", flush=True)
    r.start()
    try:
        t0 = time.monotonic()
        while not segundos or time.monotonic() - t0 < segundos: time.sleep(0.2)
    except KeyboardInterrupt: pass
    r.para = True; r.join(2)
    with cerrojo:
        print(); f.write("\n")
        for l in resumen(filas) or ["ninguna trama: ¿está la radio en modo APRS, y con la versión que las escribe?"]: print(l); f.write("# " + l + "\n")
        f.close()
    print(f"Guardado en {ruta}")


def autoprueba():
    import tempfile, types
    a = lee("aprs 144.800000 EA7AAA-9 fx25 fec dBm -101 km 42.5 via -")
    assert a == {"mhz": 144.8, "de": "EA7AAA-9", "forma": "fx25", "como": "fec", "dbm": -101, "km": 42.5, "via": ""}, a
    b = lee("aprs 144.800000 EA7BBB ax25 clean dBm -80 km - via ED7YAA-3"); assert b["km"] is None and b["via"] == "ED7YAA-3"
    for x in ("", "fm 144.800000 dBm -99 noise 66 sq 4 shut", "aprs 144.8", "RT-880G emisora"): assert lee(x) is None, x
    s = "\n".join(resumen([("larga", a)] * 3 + [("larga", b), ("corta", b)]))
    assert "larga: 4 tramas de 2 estaciones" in s and "corta: 1 tramas" in s and "42.5 km, -101 dBm, FX.25" in s, s
    assert re.search(r"FX\.25 +3 +1 +0 +0 +3", s) and re.search(r"EA7AAA-9 +3 +0 +3 +0 +3 +3 +-101 +-101 +42\.5", s) and re.search(r"EA7BBB +1 +1 +0 +0 +0 +0 +- +- +-", s), s
    guion = [b"RT-880G emisora\r\naprs 144.800000 EA7AAA-9 fx25 fec dBm -101 km 42.5 via -\r\nfm 144.800000 dBm -99 noise 66 sq 4 shut\r\n"]
    class Puerto:
        def open(self): pass
        def read(self, n):
            if guion: return guion.pop(0)
            time.sleep(0.02); return b""
        def reset_input_buffer(self): pass
        def close(self): pass
    viejo = sys.modules.get("serial"), sys.stdin, sys.stdout
    sys.modules["serial"] = types.SimpleNamespace(Serial=Puerto, SerialException=OSError)
    with tempfile.TemporaryDirectory() as t:
        ruta = os.path.join(t, "o.txt")
        try: sys.stdin = iter([]); sys.stdout = open(os.devnull, "w", encoding="utf-8"); escucha("COM3", 1, ruta)
        finally:
            sys.stdout.close(); sys.stdin, sys.stdout = viejo[1], viejo[2]
            if viejo[0]: sys.modules["serial"] = viejo[0]
            else: del sys.modules["serial"]
        assert lee_archivo(ruta) == [("", a)], lee_archivo(ruta)
    print("aprs_oidas: autoprueba correcta")


def main():
    for x in (sys.stdout, sys.stderr):
        if hasattr(x, "reconfigure"): x.reconfigure(errors="replace")
    if sys.argv[1:] == ["--autoprueba"]: return autoprueba()
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("puerto", nargs="?"); p.add_argument("-s", dest="segundos", type=float, default=0)
    p.add_argument("-o", dest="salida"); p.add_argument("--lee")
    o = p.parse_args()
    if o.lee: print("\n".join(resumen(lee_archivo(o.lee)) or ["ninguna trama"])); return
    if not o.puerto: p.error("di el puerto: py tools\\aprs_oidas.py COM3")
    escucha(o.puerto, o.segundos, o.salida)


if __name__ == "__main__":
    main()
