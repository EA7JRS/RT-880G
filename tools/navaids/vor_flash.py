#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Los VOR del mundo para la flash externa, del navaids.csv de OurAirports (dominio público, ourairports.com/data):
    vor_flash.py navaids.csv emisora/datos/vor.dat AAAA-MM-DD
Se cambian dos frecuencias y se quita Albacete, que no cuadran con el AIP de ENAIRE, ENR 4.1 (AIRAC 10/26).
El formato está en emisora/src/faros.h."""
import csv, struct, sys, unicodedata, zlib
LETRAS = "\0ABCDEFGHIJKLMNOPQRSTUVWXYZ -/.'"
TOPE = 15 * 4096


def limpio(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode().upper()
    s = " ".join("".join(c if c in LETRAS[1:] else " " for c in s).split())
    if len(s) <= 12: return s
    p = s[:12]
    if s[12] != " " and " " in p[4:]: p = p[:p.rindex(" ")]      # mejor una palabra menos que una a medias
    return p.rstrip(" -/.")


def lee(archivo):
    filas = set()
    for x in csv.DictReader(archivo):
        i, khz = x["ident"], int(x["frequency_khz"] or 0)
        if not x["type"].startswith("VOR") or not (2 <= len(i) <= 3 and i.isascii() and i.isalpha() and i.isupper()): continue
        if x["iso_country"] == "ES":
            if x["name"].startswith("Albacete"): continue
            khz = {"Reus": 116850, "Getafe": 112050}.get((x["name"].split() or [""])[0], khz)
        if not 108000 <= khz <= 117950 or khz % 50: continue
        la, lo = round(float(x["latitude_deg"]) * 1e4), round(float(x["longitude_deg"]) * 1e4)
        assert abs(la) <= 900000 and abs(lo) <= 1800000
        v = x["slaved_variation_deg"]
        v = 1023 if not v or abs(float(v)) > 51 else round(float(v) * 10) + 512
        filas.add(((khz - 108000) // 50, i, limpio(x["name"]), la, lo, v))
    return sorted(filas)


def junta(filas, fecha):
    ind, cuerpo = [0] * 201, b""
    for c, i, nom, la, lo, v in filas:
        ind[c + 1] += 1
        k = 0
        for q in i.ljust(3, "\0"): k = k * 27 + LETRAS.index(q)
        n = 0
        for j, q in enumerate(nom): n |= LETRAS.index(q) << 5 * j
        cuerpo += (k | (la + 900000) << 15 | (lo + 1800000) << 36 | v << 58 | n << 68).to_bytes(16, "little")
    for c in range(200): ind[c + 1] += ind[c]
    d = struct.pack("<201H", *ind) + cuerpo
    cab = struct.pack("<4sHHII", b"VORS", 1, len(filas), int(fecha.replace("-", "")), zlib.crc32(d))
    d = cab + struct.pack("<I", zlib.crc32(cab)) + d
    if len(d) > TOPE: raise SystemExit(f"{len(d)} bytes: no caben en {TOPE}")
    return d


if __name__ == "__main__":
    with open(sys.argv[1], encoding="utf-8", newline="") as f: filas = lee(f)
    d = junta(filas, sys.argv[3])
    with open(sys.argv[2], "wb") as f: f.write(d)
    print(len(filas), "VOR,", len(d), "bytes de", TOPE)
