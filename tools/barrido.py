# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Barrido de nivel automático: un tinySA Ultra de generador, y la RT-880G y la DM-32 escuchando, una o las dos.

  py tools\\barrido.py COM3 --gen COM7 --perdida 30 --mhz 125 --modo am
  py tools\\barrido.py COM3 --gen COM7 --perdida 30 --mhz 145.5 --modo fm --desv 3000
  py tools\\barrido.py --autoprueba

Baja el nivel paso a paso y en cada uno apunta lo que dice la radio: dBm, ruido, ganancia, audio, SINAD y si abre. Al acabar da la
tabla, la corrección del dBm, el nivel al que abre el silenciador y el de 12 y 20 dB de SINAD. Todos los niveles son los que
llegan a la radio: el del tinySA menos la pérdida (atenuadores y cable), que hay que decir con --perdida.

Antes: la radio sintonizada en esa frecuencia y ese modo; para el SINAD, en FM y con la pantalla DIAG (RT-880G) o el medidor
de SINAD (DM-32) a la vista. La DM-32, con Cable = Debug log. La tinySA-App, cerrada: el puerto es de un solo programa.

LA PTT, BLOQUEADA, Y ATENUADORES EN MEDIO: una radio transmitiendo quema el tinySA.

La traza queda en barrido-FECHA-HORA.txt y también la lee «traza.py --lee». Las órdenes del tinySA son las de su código
fuente (erikkaashoek/tinySA, sa_cmd.c y main.c)."""
import argparse, os, re, statistics, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import traza

GEN_MIN, GEN_MAX = -115, -19        # dBm del tinySA Ultra; por debajo de -72 su nivel es menos exacto
GEN_FINO = -72
PROMPT = b"ch> "


class Fallo(Exception): pass


class TinySA:
    def __init__(self, puerto):
        import serial
        try: self.s = serial.Serial(puerto, 115200, timeout=0.1)
        except (serial.SerialException, OSError) as e: raise Fallo(f"no puedo abrir el tinySA en {puerto}: ¿está encendido, y la tinySA-App cerrada? ({e})")
        try:
            v = self.orden("version", 2)
            if "tinySA4" not in v: raise Fallo(f"en {puerto} no hay un tinySA Ultra; contesta: {v[:60] or 'nada'}")
            self.version = " ".join(v.split())
        except Exception:
            self.s.close(); raise

    def orden(self, texto, espera=5):
        """Manda una orden y devuelve lo que contesta, sin el eco ni el «ch> ». Si no hay «ch> », la repite una vez."""
        for _ in range(2):
            self.s.reset_input_buffer(); self.s.write(texto.encode() + b"\r")
            got = b""; fin = time.monotonic() + espera
            while time.monotonic() < fin and not got.endswith(PROMPT): got += self.s.read(64)
            if got.endswith(PROMPT):
                r = got[:-len(PROMPT)].decode("ascii", "replace")
                r = r.split("\n", 1)[1].strip() if "\n" in r else ""
                if r.startswith("usage") or r.endswith("?"): raise Fallo(f"el tinySA no entiende «{texto}»: {r[:80]}")
                return r
        raise Fallo(f"el tinySA no contesta a «{texto}»")

    def prepara(self, hz, modo, tono, prof, desv):
        # «mode» solo reinicia los ajustes si cambia de modo: la salida se apaga siempre a mano
        for o in ("mode low output", "output off", f"level {GEN_MIN}", f"freq {hz}"): self.orden(o)
        if modo == "cw": self.orden("modulation off"); return
        self.orden(f"modulation {modo}"); self.orden(f"modulation freq {tono}")
        self.orden(f"modulation depth {prof}" if modo == "am" else f"modulation deviation {desv}")

    def apaga(self):
        try: self.orden("output off", 2)
        finally: self.s.close()


def pasos(de, a, paso, perdida):
    """Los niveles del tinySA, de mayor a menor, para barrer de «de» a «a» dBm en la radio."""
    g, fin = min(GEN_MAX, round(de + perdida)), max(GEN_MIN, round(a + perdida))
    if g < fin: raise Fallo(f"con {perdida:g} dB de pérdida, a la radio le llegan de {GEN_MAX - perdida:g} a {GEN_MIN - perdida:g} dBm: cambia --de o --a")
    return list(range(g, fin - 1, -paso))


def mide(nivel, datos):
    """Lo que ha dicho una radio en un paso, en una fila."""
    r = [d for d in datos if "noise" in d]; s = [d["sinad"] for d in datos if d["modo"] == "sinad"]
    m = lambda k: statistics.median(d[k] for d in r if k in d) if any(k in d for d in r) else None
    return {"nivel": nivel, "n": len(r), "dbm": m("dbm"), "ruido": m("noise"), "gan": m("gain"), "af": m("af"),
            "sinad": statistics.median(s) if s else None, "abre": 100 * sum(d["abierto"] for d in r) // len(r) if r else None}


def cruce(filas, objetivo):
    """El nivel más bajo con ese SINAD, a línea recta entre los dos pasos donde se pierde."""
    v = sorted(((f["nivel"], f["sinad"] if f["sinad"] is not None else 0.0) for f in filas), reverse=True)
    for (n1, s1), (n2, s2) in zip(v, v[1:]):
        if s1 >= objetivo > s2: return n1 + (n2 - n1) * (s1 - objetivo) / (s1 - s2)
    return None


def informe(radio, vacio, filas, perdida):
    c = lambda x, f="{:.0f}": "-" if x is None else f.format(x)
    out = [f"{radio}", "  a la radio  marca  difer.  ruido  ganancia  audio  SINAD  abierto"]
    for f in ([dict(vacio, nivel=None)] if vacio else []) + filas:
        n = f["nivel"]; dif = f["dbm"] - n if n is not None and f["dbm"] is not None else None
        ast = "*" if n is not None and n + perdida < GEN_FINO else " "
        cab = "   apagado " if n is None else f"{n:8.1f}{ast}  "
        out.append(f"  {cab}{c(f['dbm']):>6}  {c(dif, '{:+.1f}'):>6}  {c(f['ruido']):>5}  {c(f['gan']):>8}  {c(f.get('af')):>5}  {c(f['sinad'], '{:.1f}'):>5}  {c(f['abre'], '{} %'):>7}")
    con = [f for f in filas if f["dbm"] is not None]
    if not con: return out + ["  sin medidas: ¿está en esa frecuencia? DM-32: Cable = Debug log"]
    # la corrección, solo donde manda la señal: 10 dB o más por encima de lo que marca el canal vacío
    suelo = vacio["dbm"] if vacio and vacio["dbm"] is not None else None
    buenas = [f["dbm"] - f["nivel"] for f in con if suelo is None or f["dbm"] >= suelo + 10]
    if len(buenas) >= 2:
        d = statistics.median(buenas)
        out.append(f"  El dBm marca {d:+.1f} dB respecto al real (entre {min(buenas):+.1f} y {max(buenas):+.1f} en {len(buenas)} pasos).")
    elif suelo is not None: out.append("  El dBm no sube lo bastante sobre el canal vacío para dar la corrección.")
    if vacio and (vacio["abre"] or 0) >= 50: out.append("  Silenciador: abierto también sin señal; pon Squelch en 1 o más para medirlo.")
    else:
        ab = []
        for f in con:                       # hasta el primer paso en que ya no abre
            if f["abre"] < 50: break
            ab.append(f["nivel"])
        out.append(f"  Silenciador: abre hasta {ab[-1]:.1f} dBm." if ab else "  Silenciador: no abre ni con la señal más fuerte.")
    if any(f["sinad"] is not None for f in filas):
        for o in (12, 20):
            x = cruce(filas, o)
            out.append(f"  {o} dB de SINAD: " + ("fuera de lo barrido." if x is None else f"{x:.1f} dBm ({10 ** ((x + 107) / 20):.2f} µV)."))
    return out


def barre(o):
    try: import serial  # noqa: F401
    except ImportError: sys.exit("falta pyserial: py -m pip install pyserial")
    if o.gen.upper() in [p.upper() for p in o.puertos]: raise Fallo("el puerto del tinySA y el de la radio son el mismo")
    if not 0.1 <= o.mhz <= 800: raise Fallo("el tinySA Ultra da onda limpia de 0,1 a 800 MHz")
    if o.paso < 1 or o.seg <= 0: raise Fallo("--paso ha de ser 1 o más y --seg mayor que 0")
    niveles = pasos(o.de if o.de is not None else GEN_MAX - o.perdida, o.a, o.paso, o.perdida)
    if o.perdida < 30: print(f"OJO: {o.perdida:g} dB no protegen al tinySA si alguien pulsa la PTT. Bloquéala.", flush=True)
    gen = TinySA(o.gen)
    ruta = o.salida or time.strftime("barrido-%Y%m%d-%H%M%S.txt")
    f = open(ruta, "w", encoding="utf-8"); cerrojo = threading.Lock(); datos = {}; ajena = {}; anota = [False]
    def di(radio, texto, suya):
        with cerrojo:
            if suya and radio.nombre == radio.puerto:
                if "RT-880G" in texto: radio.nombre = "RT-880G"
                elif re.match(r"\[\s*\d+\.\d{3}\] ", texto): radio.nombre = "DM-32"
            l = f"{time.strftime('%H:%M:%S')} {radio.nombre:<8} | {texto}"; f.write(l + "\n"); f.flush()
            if not suya: print(l, flush=True); return
            d = traza.lee(texto)
            if not d or not anota[0]: return
            if abs(d["mhz"] - o.mhz) > 0.01: ajena[radio] = d["mhz"]
            else: datos.setdefault(radio, []).append(d)
    def nota(t): f.write(f"# nota: {t}\n"); f.flush()
    def paso(t):
        with cerrojo: anota[0] = False; datos.clear(); nota(t)
        time.sleep(o.calma)
        with cerrojo: anota[0] = True
        time.sleep(o.seg)
        with cerrojo: anota[0] = False; return {r: list(v) for r, v in datos.items()}
    rs = [traza.Radio(p, di) for p in o.puertos]; vacio = {}; filas = {r: [] for r in rs}; error = None
    try:
        print(f"{gen.version}\n{len(niveles)} pasos, unos {(len(niveles) + 1) * (o.seg + o.calma) / 60:.0f} min. Ctrl+C para acabar antes.", flush=True)
        gen.prepara(round(o.mhz * 1e6), o.modo, o.tono, o.prof, o.desv)
        for r in rs: r.start()
        time.sleep(o.calma)
        for r, d in paso(f"{o.mhz:g} apagado").items(): vacio[r] = mide(None, d)
        if not vacio:
            m = ", ".join(f"{r.nombre} está en {x:.4f} MHz" for r, x in ajena.items())
            raise Fallo(f"ninguna radio da medidas en {o.mhz:g} MHz" + (f": {m}" if m else ". RT-880G encendida; DM-32 en Cable = Debug log"))
        for i, g in enumerate(niveles):
            gen.orden(f"level {g}")
            if not i: gen.orden("output on")
            n = g - o.perdida; got = paso(f"{n:.1f} dBm")
            for r in rs:
                if r in vacio: filas[r].append(mide(n, got.get(r, [])))
            print(f"{i + 1:>3}/{len(niveles)}  {n:7.1f} dBm  " + "   ".join(
                f"{r.nombre}: {'-' if x['dbm'] is None else format(x['dbm'], '.0f')}, ruido {'-' if x['ruido'] is None else format(x['ruido'], '.0f')}"
                + (f", SINAD {x['sinad']:.1f}" if x["sinad"] is not None else "") for r in rs if r in vacio for x in filas[r][-1:]), flush=True)
    except KeyboardInterrupt: print("\nParado: el resumen es de lo medido.", flush=True)
    except (Fallo, OSError) as e: error = e
    finally:
        for r in rs: r.para = True
        try: gen.apaga()
        except (Fallo, OSError): print("NO HE PODIDO APAGAR LA SALIDA DEL TINYSA: apágala a mano.", flush=True)
        for r in rs:
            if r.is_alive(): r.join(2)
        with cerrojo:
            mod = {"am": f"AM, tono {o.tono} Hz al {o.prof} %", "fm": f"FM, tono {o.tono} Hz, ±{o.desv} Hz", "cw": "portadora sola"}[o.modo]
            t = [f"BARRIDO {o.mhz:g} MHz, {mod}, pérdida {o.perdida:g} dB"]
            for r in rs:
                if filas[r]: t += [""] + informe(r.nombre, vacio.get(r), filas[r], o.perdida)
            if any(filas.values()): t += ["", "* tinySA por debajo de -72 dBm: su nivel es menos exacto."]
            f.write("\n")
            for l in t: f.write("# " + l + "\n")
            f.close()
    if any(filas.values()): print("\n" + "\n".join(t))
    print(f"\nGuardado en {ruta}")
    if error: raise error if isinstance(error, Fallo) else Fallo(f"se ha perdido el tinySA: {error}")
    return vacio, filas


def autoprueba():
    import math, tempfile, types
    assert pasos(-50, -60, 5, 30) == [-20, -25, -30] and pasos(-10, -145, 50, 30) == [-19, -69]
    try: pasos(-10, -20, 5, 30); assert False
    except Fallo: pass
    assert abs(cruce([{"nivel": -110, "sinad": 22.0}, {"nivel": -115, "sinad": 17.0}, {"nivel": -120, "sinad": 7.0}], 12) + 117.5) < 1e-9
    assert cruce([{"nivel": -110, "sinad": 22.0}], 12) is None
    # un tinySA Ultra que hace lo que su código, y dos radios que oyen lo que él saca menos 30 dB
    est = {"on": False, "nivel": -19, "hz": 0, "mod": "", "ordenes": [], "calla": 1, "marca": "tinySA4_v1.4-335", "muere": None}
    class Puerto:
        def __init__(self, port=None, baudrate=None, timeout=None): self.port, self.b, self.t = port, b"", 0
        def open(self): pass
        def close(self): pass
        def reset_input_buffer(self): self.b = b""
        def write(self, x):
            o = x.decode().strip(); est["ordenes"].append(o); p = o.split(); r = ""
            if est["muere"] and o.startswith("level -29"): est["muere"] = "ya"
            if est["muere"] == "ya": raise OSError("desenchufado")
            if o == "level -24" and est["calla"]: est["calla"] = 0; self.b = x; return      # una vez no contesta
            if p[0] == "version": r = est["marca"] + "\r\nHW Version:V0.4.6 \r\n"
            elif o in ("output on", "output off"): est["on"] = o.endswith("on")
            elif p[0] == "level": est["nivel"] = int(p[1])
            elif p[0] == "freq": est["hz"] = int(p[1])
            elif p[0] == "modulation": est["mod"] = p[1] if len(p) == 2 else est["mod"]
            elif o != "mode low output": r = p[0] + "?\r\n"
            self.b = x + b"\n" + r.encode() + PROMPT
        def read(self, n):
            if self.port == "GEN":
                if not self.b: time.sleep(0.01)
                v, self.b = self.b[:7], self.b[7:]; return v
            time.sleep(0.02); self.t += 1
            real = est["nivel"] - 30 if est["on"] else -200
            suma = lambda a, b: 10 * math.log10(10 ** (a / 10) + 10 ** (b / 10))
            if self.port == "R1":
                if self.t == 1: return b"RT-880G emisora\r\n"
                d = suma(real, -122) + 4; ab = real > -112
                l = f"fm 145.500000 dBm {d:.0f} noise {20 if ab else 66} glitch 0 snr 0 quiet 0 gain 0 af {300 if ab else 40} sq 4 {'open' if ab else 'shut'}\r\n"
                sin = max(0.0, min(40.0, real + 130))
                return (l + (f"sinad 145.500000 {sin:.1f} dB  psof {sin:.1f} dB  dBm -99\r\n" if sin > 3 else "")).encode()
            return f"[ {self.t / 10:.3f}] fm 145.500000 dBm {suma(real, -118) - 2:.0f} noise 50 glitch 0 snr 3 quiet 0 gain 0 sq 0 open\r\n".encode()
    viejo = sys.modules.get("serial"), sys.stdout
    sys.modules["serial"] = types.SimpleNamespace(Serial=Puerto, SerialException=OSError)
    base = tempfile.mkdtemp()
    def corre(mhz=145.5, **k):
        o = argparse.Namespace(puertos=["R1", "R2"], gen="GEN", mhz=mhz, modo="fm", perdida=30.0, de=None, a=-129.0, paso=5, seg=0.12, calma=0.05,
                               tono=1000, prof=30, desv=3000, salida=os.path.join(base, f"{len(est['ordenes'])}.txt"))
        for c, v in k.items(): setattr(o, c, v)
        return barre(o), o.salida
    espera = TinySA.orden.__defaults__; TinySA.orden.__defaults__ = (0.4,)
    sys.stdout = open(os.devnull, "w")
    try:
        (vacio, filas), ruta = corre()
        assert est["on"] is False and est["ordenes"][-1] == "output off" and est["hz"] == 145500000 and est["mod"] == "fm"
        i = est["ordenes"].index("output on"); assert "output off" in est["ordenes"][:i] and est["ordenes"][i - 1] == "level -19"      # nunca suena antes de estar listo
        assert "modulation freq 1000" in est["ordenes"] and "modulation deviation 3000" in est["ordenes"] and est["ordenes"].count("level -24") == 2
        t = open(ruta, encoding="utf-8").read()
        assert "RT-880G" in t and "DM-32" in t and "marca +4" in t and "marca -2" in t, t
        assert re.search(r"-49\.0\s+-45\s+\+4\.0\s+20\s+0\s+300\s+40\.0", t) and re.search(r"-49\.0\s+-51\s+-2\.0\s+50\s+0\s+-\s+-\s+100 %", t), t      # el audio, solo de la radio que lo da
        assert "abre hasta -109.0 dBm" in t and "abierto también sin señal" in t and "12 dB de SINAD: -118.0 dBm (0.28 µV)" in t and "20 dB de SINAD: -110.0 dBm" in t, t
        assert len(traza.lee_archivo(ruta)) > 100
        for mal, dice in ((dict(mhz=144.0), "está en 145.5"), (dict(gen="r1"), "el mismo"), (dict(mhz=900), "800 MHz")):
            try: corre(**mal); assert False, mal
            except Fallo as e: assert dice in str(e), e
            assert not est["on"]
        est["marca"] = "tinySA_v1.4-217"
        try: corre(); assert False
        except Fallo as e: assert "Ultra" in str(e)
        est["marca"] = "tinySA4_v1.4"; est["muere"] = "luego"               # se desenchufa a mitad: queda lo medido
        try: corre(salida=os.path.join(base, "m.txt")); assert False
        except Fallo as e: assert "perdido" in str(e)
        assert "-49.0" in open(os.path.join(base, "m.txt"), encoding="utf-8").read()
    finally:
        sys.stdout = viejo[1]; TinySA.orden.__defaults__ = espera
        if viejo[0]: sys.modules["serial"] = viejo[0]
        else: del sys.modules["serial"]
    print("barrido: autoprueba correcta")
    return t


def main():
    for x in (sys.stdout, sys.stderr):
        if hasattr(x, "reconfigure"): x.reconfigure(errors="replace")
    if sys.argv[1:] == ["--autoprueba"]: autoprueba(); return
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("puertos", nargs="+", help="el puerto de la radio, o los de las dos")
    p.add_argument("--gen", required=True, help="el puerto del tinySA Ultra")
    p.add_argument("--perdida", required=True, type=float, help="dB entre el tinySA y la radio: atenuadores y cable")
    p.add_argument("--mhz", required=True, type=float); p.add_argument("--modo", choices=("am", "fm", "cw"), required=True)
    p.add_argument("--de", type=float, help="nivel más alto en la radio, dBm (de serie, el máximo posible)")
    p.add_argument("--a", type=float, default=-130, help="nivel más bajo, dBm (-130)")
    p.add_argument("--paso", type=int, default=3, help="dB (3)"); p.add_argument("--seg", type=float, default=6, help="segundos por paso (6)")
    p.add_argument("--calma", type=float, default=2, help="segundos que se tiran tras cada cambio (2)")
    p.add_argument("--tono", type=int, default=1000, help="Hz (1000)"); p.add_argument("--prof", type=int, default=30, help="AM, %% (30)")
    p.add_argument("--desv", type=int, default=3000, help="FM, Hz (3000; en canal de 12,5 kHz, 1500)"); p.add_argument("-o", dest="salida")
    try: barre(p.parse_args())
    except Fallo as e: sys.exit(f"ERROR: {e}")


if __name__ == "__main__":
    main()
