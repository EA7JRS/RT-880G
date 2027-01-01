#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Firma una release del RT-880G con la clave Ed25519 de EA7JRS. En Windows, Linux y macOS.

  py tools\\firmar_release.py --prueba          comprueba que la clave privada es la pareja de keys/allowed_signers
  py tools\\firmar_release.py CARPETA           firma el SHA256SUMS de la carpeta con los archivos de la release

En CARPETA van todos los archivos de la release, bajados de GitHub. Comprueba cada uno contra SHA256SUMS y las imágenes
como verify_release.py; si algo falta o no cuadra, no firma. Deja SHA256SUMS.sig, que se sube a la release. No sube nada.
La clave privada se queda en el ordenador: de serie ~/.ssh/ea7jrs_rt880g (--clave para otra). Necesita ssh-keygen, que
viene con Windows 10 y 11.
"""
import argparse, glob, hashlib, os, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_release as v


def firma(ruta, clave, firmantes):
    """Firma el archivo y comprueba la firma con la clave pública. Devuelve el fallo, o None."""
    if not os.path.exists(clave):
        return "no está la clave privada %s: muévela ahí desde la carpeta donde la creaste, o indica dónde está con --clave" % clave
    if clave.lower().endswith(".pub"):
        return "esa es la clave pública: hace falta la otra, sin .pub"
    sig = ruta + ".sig"
    if os.path.exists(sig):
        os.remove(sig)
    try:
        r = subprocess.run(["ssh-keygen", "-Y", "sign", "-f", clave, "-n", v.ESPACIO, ruta])   # pide la contraseña, si la hay
    except FileNotFoundError:
        return "no está ssh-keygen (en Windows: Configuración > Características opcionales > Cliente OpenSSH)"
    if r.returncode or not os.path.exists(sig):
        return "ssh-keygen no ha firmado"
    e = v.firma(ruta, sig, firmantes)
    if e:
        os.remove(sig)
        return "la clave no es la de %s: %s" % (os.path.basename(firmantes), e)
    return None


def revisa(carpeta):
    """Los fallos de la carpeta y cuántos archivos cuadran."""
    s = os.path.join(carpeta, "SHA256SUMS")
    if not os.path.exists(s):
        return ["no está SHA256SUMS en %s" % carpeta], 0
    fallos, n, puestos = [], 0, set()
    for linea in open(s, encoding="utf-8"):
        p = linea.split()
        if not p:
            continue
        nombre = p[1].lstrip("*") if len(p) == 2 else ""
        if not nombre or os.path.basename(nombre) != nombre:
            fallos.append("línea rara en SHA256SUMS: " + linea.strip())
            continue
        puestos.add(nombre)
        ruta = os.path.join(carpeta, nombre)
        if not os.path.exists(ruta):
            fallos.append("falta " + nombre)
            continue
        datos = open(ruta, "rb").read()
        mal = [] if hashlib.sha256(datos).hexdigest() == p[0].lower() else ["el SHA-256 no coincide"]
        if nombre.endswith(".bin"):
            mal += v.imagen(datos)
        fallos += ["%s: %s" % (nombre, m) for m in mal]
        n += not mal
    if not any(x.endswith(".bin") for x in puestos):
        fallos.append("SHA256SUMS no lleva ninguna imagen .bin")
    fallos += ["%s no está en SHA256SUMS" % os.path.basename(x) for x in sorted(glob.glob(os.path.join(carpeta, "*.bin")))
               if os.path.basename(x) not in puestos]
    return fallos, n


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("carpeta", nargs="?")
    a.add_argument("--prueba", action="store_true", help="solo comprueba la clave")
    a.add_argument("--clave", default=os.path.join(os.path.expanduser("~"), ".ssh", "ea7jrs_rt880g"))
    a.add_argument("--claves", default=os.path.join(v.RAIZ, "keys", "allowed_signers"))
    o = a.parse_args(argv)
    if o.prueba:
        with tempfile.TemporaryDirectory() as d:
            r = os.path.join(d, "prueba")
            open(r, "wb").write(b"prueba de firma del RT-880G\n")
            e = firma(r, o.clave, o.claves)
        print("FALLO: " + e if e else "Clave correcta: firma y se comprueba con keys/allowed_signers.")
        return 1 if e else 0
    if not o.carpeta:
        a.error("falta la carpeta de la release, o --prueba")
    fallos, n = revisa(o.carpeta)
    if not fallos:
        e = firma(os.path.join(o.carpeta, "SHA256SUMS"), o.clave, o.claves)
        fallos = [e] if e else []
    for e in fallos:
        print("FALLO: " + e)
    if fallos:
        print("Sin firmar.")
        return 1
    print("%d archivos correctos. Sube a la release: %s" % (n, os.path.join(o.carpeta, "SHA256SUMS.sig")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
