#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
"""Lo que entiende la radio de cada trama, contra aprslib y contra decode_aprs de Dire Wolf.

  radio_bench pista.raw modem 0 0 lista > pista.tsv
  cruce.py pista.tsv [ruta a decode_aprs]

Compara la posición (0,0002 grados; con cifras en blanco, su caja), la velocidad (2 km/h), el rumbo (1 grado) y la altitud
(2 m) de las tramas distintas. Que la radio dé una altitud que los otros no buscan no cuenta.
Sale con 1 si alguna trama da datos distintos en la radio y en los dos a la vez.
"""
import os, re, subprocess, sys, warnings
warnings.simplefilter("ignore")
import aprslib

def lee(ruta):
    vistas = {}
    for linea in open(ruta, "rb").read().split(b"\n"):
        c = linea.split(b"\t")
        if len(c) != 9: continue
        f = lambda x: float(x) if x else None
        vistas[c[1].decode("latin-1")] = dict(tipo=int(c[2]), lat=f(c[3]), lon=f(c[4]), rumbo=int(c[5]), vel=int(c[6]), alt=int(c[7]), amb=int(c[8]))
    return vistas

def de_aprslib(tnc2):
    try: p = aprslib.parse(tnc2.rstrip("\r"))
    except Exception: return None
    if "latitude" not in p: return {}
    return dict(lat=p["latitude"], lon=p["longitude"], vel=p.get("speed"), rumbo=p.get("course"), alt=p.get("altitude"))

POS = re.compile(r"^([NS]) (\d+) ([\d.]+), ([EW]) (\d+) ([\d.]+)(.*)$")
def de_direwolf(prog, lista):
    res = {}
    datos = os.path.dirname(os.path.dirname(os.path.abspath(prog)))       # sus tablas (data/tocalls.yaml): sin ellas no quita las marcas de Kenwood
    for d in (datos, os.path.join(datos, ".."), "."):
        if os.path.exists(os.path.join(d, "data", "tocalls.yaml")): datos = d; break
    for t in lista:
        sal = subprocess.run([prog], input=(t.rstrip("\r") + "\n").encode("latin-1"), capture_output=True, cwd=datos).stdout.decode("latin-1")
        d = {}
        for l in sal.split("\n"):
            m = POS.match(re.sub(r"\x1b\[[0-9;]*m", "", l).rstrip("\r"))
            if not m: continue
            d = dict(lat=(int(m[2]) + float(m[3]) / 60) * (1 if m[1] == "N" else -1), lon=(int(m[5]) + float(m[6]) / 60) * (1 if m[4] == "E" else -1))
            v = re.search(r"(\d+) km/h", m[7]); r = re.search(r"course (\d+)", m[7]); a = re.search(r"alt (-?\d+) m", m[7])
            if v: d["vel"] = int(v[1])
            if r: d["rumbo"] = int(r[1])
            if a: d["alt"] = int(a[1])
        res[t] = d
    return res

def difiere(n, o):
    """'' si coinciden; si no, en qué."""
    tn, to = n["lat"] is not None, "lat" in o
    if not tn and not to: return ""
    if tn and not to: return "posición solo en la radio"
    if to and not tn: return "sin posición en la radio"
    mal = []
    caja = (2e-4, 0.002, 0.02, 0.2, 1.1)[min(n["amb"], 4)]      # con cifras en blanco, unos la dan en una esquina y otros en el centro
    if abs(n["lat"] - o["lat"]) > caja or abs(n["lon"] - o["lon"]) > caja: mal.append("posición %.5f %.5f / %.5f %.5f" % (n["lat"], n["lon"], o["lat"], o["lon"]))
    if o.get("vel") is not None and abs(max(n["vel"], 0) - o["vel"]) > 2: mal.append("velocidad %d / %.1f" % (n["vel"], o["vel"]))
    if o.get("rumbo") is not None and o.get("vel") and n["vel"] > 0 and abs((n["rumbo"] - o["rumbo"] + 180) % 360 - 180) > 1: mal.append("rumbo %d / %d" % (n["rumbo"], o["rumbo"]))
    if o.get("alt") is not None and n["alt"] == -99999: mal.append("altitud no / %s" % o["alt"])
    elif o.get("alt") is not None and abs(n["alt"] - o["alt"]) > 2: mal.append("altitud %d / %.1f" % (n["alt"], o["alt"]))
    return "; ".join(mal)

def resumen(nombre, nuestras, otro):
    r = {t: difiere(n, otro[t]) for t, n in nuestras.items() if otro.get(t) is not None}
    con = sum(1 for t in r if nuestras[t]["lat"] is not None or "lat" in otro[t])
    print("%s: lee %d; de %d con posición en alguno de los dos, %d iguales y %d distintas" % (nombre, len(r), con, con - sum(1 for v in r.values() if v), sum(1 for v in r.values() if v)))
    return r

if __name__ == "__main__":
    n = lee(sys.argv[1])
    print("%d tramas distintas; la radio no da por APRS %d" % (len(n), sum(1 for v in n.values() if v["tipo"] < 0)))
    a = resumen("aprslib", n, {t: de_aprslib(t) for t in n})
    d = resumen("Dire Wolf", n, de_direwolf(sys.argv[2], list(n))) if len(sys.argv) > 2 else {}
    graves = 0
    for t in sorted(n):
        qa, qd = a.get(t), d.get(t)
        if not qa and not qd: continue
        los_dos = bool(qa) and (bool(qd) or len(sys.argv) <= 2)
        graves += los_dos
        print("%s %s\n      aprslib: %s\n      Dire Wolf: %s" % ("**" if los_dos else "  ", t.rstrip("\r")[:160], "no la lee" if qa is None else qa or "igual", "-" if qd is None else qd or "igual"))
    print("%d tramas en las que la radio difiere de los dos" % graves)
    sys.exit(1 if graves else 0)
