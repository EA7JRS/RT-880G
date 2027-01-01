#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Lee el diagnóstico de la RT-880G por el cable y analiza las capturas de PA5.

  rt880_diag.py informe PUERTO -o informe.txt        informe completo (necesita pyserial)
  rt880_diag.py orden PUERTO "F145500000" P0 -o tono.txt
  rt880_diag.py pa5 tono.txt [--tono 1000] [--wav tono.wav] [--psof]
  rt880_diag.py sinad PUERTO --hz 145500000 [-n 10] [--psof] [-o sinad.txt]
  rt880_diag.py plano PUERTO --hz 145500000 [-n 8] [-o plano.txt]
  rt880_diag.py ppm --nominal 145500000 --medida 145500029      error del cristal y el Freq trim que corrige

sinad: con el diagnóstico cargado y un generador con un tono de 1 kHz en la toma de antena, mide el SINAD del audio
del BK4819 en PA5 (docs/MEDIDA-SINAD.md). --psof aplica la ponderación psofométrica de la UIT-T O.41, como pide la ETSI.

plano: con el diagnóstico cargado y SIN señal en la frecuencia, compara el soplido en PA5 con el audio normal del chip y
con el plano (orden N). El soplido trae todas las frecuencias, así que no hace falta generador.

No carga firmware ni escribe en la radio: solo envía órdenes de texto al diagnóstico."""
import argparse, cmath, math, re, struct, sys, time, wave, zlib

RATE = 8000


def parse_all(text):
    """Todas las capturas completas y con la suma correcta, en orden."""
    out = []
    for block in text.split("pa5_modo=")[1:]:
        rows = {int(a, 16): d for a, d in re.findall(r"^pa5:([0-9A-F]{3}):([0-9A-F]{96})\s*$", block, re.M)}
        crc = re.search(r"^pa5_crc32=([0-9A-F]{8})", block, re.M)
        data = [int(rows[i][k:k + 3], 16) for i in range(0, 2048, 32) if i in rows for k in range(0, 96, 3)]
        if len(data) == 2048 and crc and zlib.crc32(struct.pack("<2048H", *data)) == int(crc[1], 16):
            out.append(data)
    return out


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


# Ponderación psofométrica de la UIT-T O.41 (la de la Rec. P.53), en dB respecto a 800 Hz; entre puntos, interpolación
# en frecuencia logarítmica. Por debajo de 16,66 Hz y por encima de 4 kHz no hay nada que medir a 8000 muestras/s
O41 = [(16.66, -85.0), (50, -63.0), (100, -41.0), (200, -21.0), (300, -10.6), (400, -6.3), (500, -3.6), (600, -2.0),
       (700, -0.9), (800, 0.0), (900, 0.6), (1000, 1.0), (1200, 0.0), (1400, -0.9), (1600, -1.7), (1800, -2.4),
       (2000, -3.0), (2500, -4.2), (3000, -5.6), (3500, -8.5), (4000, -15.0)]


def o41_db(f):
    if f <= O41[0][0]: return -85.0
    if f >= O41[-1][0]: return O41[-1][1]
    for (f0, a0), (f1, a1) in zip(O41, O41[1:]):
        if f <= f1:
            t = (math.log(f) - math.log(f0)) / (math.log(f1) - math.log(f0))
            return a0 + t * (a1 - a0)


def fft(x):
    """Transformada rápida de radix 2 (n potencia de 2), sin dependencias."""
    n = len(x)
    if n == 1: return [complex(x[0])]
    ev, od = fft(x[0::2]), fft(x[1::2])
    out = [0j] * n
    for k in range(n // 2):
        t = cmath.exp(-2j * math.pi * k / n) * od[k]
        out[k], out[k + n // 2] = ev[k] + t, ev[k] - t
    return out


def power(x, psof):
    """Potencia media de x; con psof, la ponderada por la O.41 (por el espectro, sin ventana: x ya sin continua)."""
    if not psof: return sum(a * a for a in x) / len(x)
    n = len(x); X = fft(x); acc = 0.0
    for k in range(1, n // 2 + 1):
        g = 10 ** (o41_db(k * RATE / n) / 10)
        acc += (2 if k < n // 2 else 1) * g * abs(X[k]) ** 2
    return acc / n / n


def fit_tone(x, f):
    """El seno de frecuencia f que mejor ajusta x (mínimos cuadrados con continua): lo que se resta para el SINAD."""
    n = len(x); w = 2 * math.pi * f / RATE
    c = [math.cos(w * i) for i in range(n)]; s_ = [math.sin(w * i) for i in range(n)]
    # sistema normal de 3 incógnitas: a·cos + b·sin + d
    M = [[sum(p * q for p, q in zip(u, v)) for v in (c, s_, [1.0] * n)] for u in (c, s_, [1.0] * n)]
    y = [sum(p * q for p, q in zip(u, x)) for u in (c, s_, [1.0] * n)]
    for i in range(3):                    # Gauss sencillo: la matriz está bien condicionada con cientos de ciclos
        for j in range(i + 1, 3):
            k = M[j][i] / M[i][i]
            M[j] = [a - k * b for a, b in zip(M[j], M[i])]; y[j] -= k * y[i]
    z = [0.0] * 3
    for i in (2, 1, 0): z[i] = (y[i] - sum(M[i][j] * z[j] for j in range(i + 1, 3))) / M[i][i]
    return [z[0] * a + z[1] * b + z[2] for a, b in zip(c, s_)]


def sinad(v, want=1000.0, psof=False):
    """SINAD de una captura: (señal + ruido + distorsión) / (ruido + distorsión), quitando el tono por ajuste.
    Busca el tono a ±3 % de want, porque el reloj del muestreo del diagnóstico (8 MHz del HICK) puede ir desviado."""
    n = len(v); mean = sum(v) / n; x = [a - mean for a in v]
    f = max((want * (1 + k / 1000) for k in range(-30, 31, 2)), key=lambda q: tone(x, q))
    f = max((f + k / 8 for k in range(-16, 17)), key=lambda q: tone(x, q))
    t = fit_tone(x, f); rest = [a - b for a, b in zip(x, t)]
    pt, pr = power(x, psof), max(power(rest, psof), 1e-12)
    return {"tono_hz": f, "total": pt, "resto": pr, "sinad_db": 10 * math.log10(max(pt, 1e-12) / pr),
            "rms": math.sqrt(sum(a * a for a in x) / n), "recortadas": sum(a <= 4 or a >= 4091 for a in v)}


def sinad_all(caps, want=1000.0, psof=False):
    """Media de varias capturas: suma de potencias (no media de dB), que es como promedia un medidor de SINAD."""
    rs = [sinad(c, want, psof) for c in caps]
    tot, res = sum(r["total"] for r in rs), sum(r["resto"] for r in rs)
    return rs, 10 * math.log10(max(tot, 1e-12) / max(res, 1e-12))


def sinad_meter(port, hz, n, want, psof, out):
    orders = [f"F{hz}"] + ["P0"] * n
    text = talk(port, orders, out, quiet=True)
    first = text.split("# > P0")[0]
    for l in first.splitlines():
        if l.startswith(("recepcion=", "error=", "rssi", "ruido", "glitch")): print(l)
    if "recepcion=si" not in first: sys.exit("la radio no ha sintonizado esa frecuencia: la medida no vale")
    caps = parse_all(text)
    if len(caps) < n: print(f"aviso: llegaron {len(caps)} de {n} capturas completas")
    if not caps: sys.exit("ninguna captura: ¿está cargado el diagnóstico y la frecuencia es de recepción?")
    rs, media = sinad_all(caps, want, psof)
    for i, r in enumerate(rs, 1):
        print(f"captura {i:2}: tono {r['tono_hz']:.1f} Hz  rms {r['rms']:.1f}  SINAD {r['sinad_db']:.1f} dB"
              + ("  RECORTE" if r["recortadas"] > 20 else ""))
    peso = " psofométrico (O.41)" if psof else ""
    print(f"SINAD{peso} medio de {len(rs)} capturas: {media:.1f} dB")
    if any(r["recortadas"] > 20 for r in rs): print("RECORTE: la medida no vale; bajar el volumen o el nivel del generador")
    elif not psof and media < 12: print("por debajo de 12 dB: subir el nivel del generador")
    elif psof and media < 20: print("por debajo de 20 dB: subir el nivel del generador")
    return media


def spectrum(caps, f, width=100.0):
    """Potencia media (unidades del ADC al cuadrado por raya) en f ± width, con ventana de Hann."""
    acc = cnt = 0
    for v in caps:
        n = len(v); mean = sum(v) / n
        X = fft([(a - mean) * (0.5 - 0.5 * math.cos(2 * math.pi * i / n)) for i, a in enumerate(v)])
        for k in range(1, n // 2):
            if abs(k * RATE / n - f) <= width: acc += abs(X[k]) ** 2; cnt += 1
    return acc / cnt


PLANO_HZ = (400, 800, 1200, 1700, 2200, 2800)


def flat_result(normal, flat):
    """Lo que cambia el soplido (dB) de normal a plano en cada frecuencia, y cuánto sube 2200 respecto a 1200."""
    d = {f: 10 * math.log10(max(spectrum(flat, f), 1e-9) / max(spectrum(normal, f), 1e-9)) for f in PLANO_HZ}
    return d, d[2200] - d[1200]


def flat_meter(port, hz, n, out):
    text = talk(port, [f"F{hz}", "N0"] + ["P0"] * n + ["N1"] + ["P0"] * n + ["N0"], out, quiet=True)
    if "recepcion=si" not in text: sys.exit("la radio no ha sintonizado esa frecuencia: la medida no vale")
    if "audio=plano" not in text: sys.exit("el chip no ha aceptado el audio plano (¿diagnóstico anterior, sin la orden N?)")
    a, b = text.split("# > N1", 1)
    a, b = parse_all(a), parse_all(b)
    if len(a) < 2 or len(b) < 2: sys.exit("faltan capturas completas: repetir")
    rms = lambda c: math.sqrt(sum(power([x - sum(v) / len(v) for x in v], False) for v in c) / len(c))
    d, tilt = flat_result(a, b)
    print(f"capturas: {len(a)} normales y {len(b)} planas; soplido {rms(a):.0f} y {rms(b):.0f} rms")
    for f in PLANO_HZ: print(f"  {f:5} Hz: {d[f]:+.1f} dB")
    print(f"2200 Hz respecto a 1200 Hz: {tilt:+.1f} dB con el audio plano")
    if any(sum(x <= 4 or x >= 4091 for x in v) > 20 for v in a + b): print("RECORTE: la medida no vale; bajar el volumen")
    elif tilt > 3: print("el desénfasis del chip se quita: el APRS gana")
    else: print("no se nota el cambio: guardar la salida (-o) y mandarla")
    return tilt


def ppm_trim(nominal, medida):
    """Error del cristal en ppm (positivo: la radio va alta) y el Freq trim en décimas de ppm que lo corrige."""
    e = (medida - nominal) / nominal * 1e6
    return e, max(-50, min(50, round(-e * 10)))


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
    apagada y encenderla después. Si el puerto no está o se cae (el CH340 a veces se suelta), lo espera y sigue."""
    try:
        import serial
    except ImportError:
        sys.exit("falta pyserial: pip install pyserial")
    s = None; line = b""; aviso = False; t0 = time.monotonic()
    def di():
        if line.strip(b"\xff\x00 "): print(line.decode("ascii", "replace"), flush=True)
    while time.monotonic() - t0 < seconds:
        if s is None:
            s = serial.Serial(); s.port, s.baudrate, s.timeout = port, 115200, 0.5
            s.dtr, s.rts = True, False
            try: s.open(); s.reset_input_buffer()
            except (serial.SerialException, OSError):
                s = None
                if not aviso: print(f"no encuentro {port} o lo usa otro programa: desenchufa y enchufa el cable USB; sigo esperando", flush=True)
                aviso = True; time.sleep(0.5); continue
            aviso = False; t0 = time.monotonic()          # el tiempo cuenta desde que hay puerto
            print(f"escuchando {port} durante {seconds} s: enciende ahora la radio (Ctrl+C para salir)", flush=True)
        try: got = s.read(256)
        except (serial.SerialException, OSError):
            try: s.close()
            except Exception: pass
            di(); line = b""; s = None; print("(el puerto se ha caído)", flush=True); continue
        for b in got:
            if b in (10, 13): di(); line = b""
            else: line += bytes([b])
    di()
    if s is None: sys.exit(f"{port} no ha aparecido: mira qué puerto es con rt880_copia.py puertos")


def talk(port, orders, out, quiet=False):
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
        if not quiet: print("\n".join(l for l in part.splitlines() if not l.startswith("pa5:")))
    if out:
        open(out, "w", encoding="ascii", errors="replace", newline="").write(text)
    return text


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
    # SINAD: tono de 1 kHz (algo desviado, como el reloj) con ruido blanco de varianza conocida; sin ponderar, el valor
    # esperado es 10·log((a²/2 + σ²)/σ²). Con ponderar, el ruido blanco baja más que el tono (que sube 1 dB): más SINAD
    import random
    rnd = random.Random(7)
    for snr in (6.0, 12.0, 20.0, 30.0):
        a = 400.0; sig2 = a * a / 2 / 10 ** (snr / 10)
        caps = [[2048 + a * math.sin(2 * math.pi * 1013.0 * i / RATE + k) + rnd.gauss(0, math.sqrt(sig2)) for i in range(2048)]
                for k in range(3)]
        _, m = sinad_all(caps, 1000.0, False)
        want = 10 * math.log10((a * a / 2 + sig2) / sig2)
        assert abs(m - want) < 0.5, (snr, m, want)
        _, mp = sinad_all(caps, 1000.0, True)
        assert mp > m + 1.0, (snr, m, mp)
    # ETSI ETR 027, 2.2.3 (el filtro del medidor de SINAD): el tono, 40 dB abajo al menos, aunque el reloj vaya desviado;
    # y sin tono, no quitar más de 1 dB del ruido
    for f in (970.0, 1000.0, 1013.0, 1029.5):
        caps = [[round(2048 + 400 * math.sin(2 * math.pi * f * i / RATE + k)) for i in range(2048)] for k in range(3)]
        for ps in (False, True):
            assert sinad_all(caps, 1000.0, ps)[1] >= 40.0, (f, ps)
    caps = [[2048 + rnd.gauss(0, 100) for i in range(2048)] for k in range(5)]
    for ps in (False, True):
        assert 0.0 <= sinad_all(caps, 1000.0, ps)[1] < 1.0, ps
    x = [math.sin(2 * math.pi * 800 * i / RATE) for i in range(2048)]
    assert abs(10 * math.log10(power(x, True) / power(x, False))) < 0.05      # 800 Hz: 0 dB en la O.41
    x = [math.sin(2 * math.pi * 1000 * i / RATE) for i in range(2048)]
    assert abs(10 * math.log10(power(x, True) / power(x, False)) - 1.0) < 0.1
    assert abs(o41_db(3000) + 5.6) < 1e-9 and o41_db(10) == -85.0
    two = "".join(sheet(sig(1000, 300)).replace("pa5_modo=0", "pa5_modo=0", 1) for _ in range(2))
    assert len(parse_all(two)) == 2
    e, t = ppm_trim(145500000, 145500029.1); assert abs(e - 0.2) < 1e-6 and t == -2
    e, t = ppm_trim(433500000, 433499870); assert abs(e + 0.2999) < 1e-3 and t == 3
    assert ppm_trim(145500000, 146500000)[1] == -50
    # plano: el mismo soplido con y sin un desénfasis de 6 dB por octava: el valor esperado sale de la respuesta exacta del filtro
    K = math.exp(-2 * math.pi * 100 / RATE)
    def hiss(seed, deemph):
        r = random.Random(seed); y = 0.0; v = []
        for _ in range(2048 + 200):
            w = r.gauss(0, 200); y = K * y + (1 - K) * w; v.append(2048 + (8 * y if deemph else w))
        return v[200:]
    _, tilt = flat_result([hiss(i, True) for i in range(8)], [hiss(50 + i, False) for i in range(8)])
    want = 10 * math.log10((1 + K * K - 2 * K * math.cos(2 * math.pi * 2200 / RATE)) / (1 + K * K - 2 * K * math.cos(2 * math.pi * 1200 / RATE)))
    assert abs(tilt - want) < 0.8 and tilt > 3, (tilt, want)
    _, tilt = flat_result([hiss(i, False) for i in range(8)], [hiss(50 + i, False) for i in range(8)])
    assert abs(tilt) < 0.8, tilt
    # escucha: el puerto no está, aparece, se cae y vuelve, sin perder las líneas de después
    import contextlib, io, types
    guion = [OSError(), None, b"uno\r\nd", OSError(), None, b"dos\r\n"]
    class Puerto:
        def _sig(self):
            v = guion.pop(0) if guion else b""
            if isinstance(v, Exception): raise v
            return v
        def open(self): self._sig()
        def read(self, n): return self._sig()
        def reset_input_buffer(self): pass
        def close(self): pass
    viejo = sys.modules.get("serial")
    sys.modules["serial"] = types.SimpleNamespace(Serial=Puerto, SerialException=OSError)
    try:
        with contextlib.redirect_stdout(io.StringIO()) as o: listen("COM9", 1)
    finally:
        if viejo: sys.modules["serial"] = viejo
        else: del sys.modules["serial"]
    t = o.getvalue().splitlines()
    assert "uno" in t and "dos" in t and "(el puerto se ha caído)" in t and "no encuentro COM9" in t[0], t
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
    a.add_argument("--psof", action="store_true")
    a = sub.add_parser("ppm"); a.add_argument("--nominal", type=float, required=True); a.add_argument("--medida", type=float, required=True)
    a = sub.add_parser("sinad"); a.add_argument("puerto"); a.add_argument("--hz", type=int, required=True)
    a.add_argument("-n", type=int, default=10); a.add_argument("--tono", type=float, default=1000.0)
    a.add_argument("--psof", action="store_true"); a.add_argument("-o", dest="out")
    a = sub.add_parser("plano"); a.add_argument("puerto"); a.add_argument("--hz", type=int, required=True)
    a.add_argument("-n", type=int, default=8); a.add_argument("-o", dest="out")
    o = p.parse_args()
    if o.c == "informe": return talk(o.puerto, ["I"], o.out)
    if o.c == "orden": return talk(o.puerto, o.ordenes, o.out)
    if o.c == "escucha": return listen(o.puerto, o.segundos)
    if o.c == "ppm":
        e, t = ppm_trim(o.nominal, o.medida)
        print(f"error: {o.medida - o.nominal:+.1f} Hz = {e:+.2f} ppm (la radio va {'alta' if e > 0 else 'baja' if e < 0 else 'justa'})")
        print(f"Freq trim: {t / 10:+.1f} ppm" + ("  (fuera de ±5 ppm: revisar la medida)" if abs(e) > 5 else ""))
        return
    if o.c == "plano": return flat_meter(o.puerto, o.hz, max(2, o.n), o.out)
    if o.c == "sinad": return sinad_meter(o.puerto, o.hz, max(1, o.n), o.tono, o.psof, o.out)
    try: v = parse_pa5(open(o.archivo, encoding="ascii", errors="replace").read())
    except FileNotFoundError: sys.exit(f"no existe {o.archivo}: la captura con «orden ... -o {o.archivo}» no llegó a guardarse")
    except ValueError as e: sys.exit(str(e))
    r = analyse(v, o.tono)
    for k, x in r.items(): print(f"{k}={x:.1f}" if isinstance(x, float) else f"{k}={x}")
    print("resultado:", verdict(r))
    if o.tono:
        caps = parse_all(open(o.archivo, encoding="ascii", errors="replace").read())
        _, m = sinad_all(caps, o.tono, o.psof)
        print(f"SINAD{' psofométrico (O.41)' if o.psof else ''} de {len(caps)} capturas: {m:.1f} dB")
    if o.wav:
        with wave.open(o.wav, "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
            w.writeframes(struct.pack("<2048h", *(max(-32768, min(32767, round((a - r["media"]) * 8))) for a in v)))


if __name__ == "__main__":
    main()
