#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Comprueba una imagen del RT-880G antes de cargarla.

  python3 tools/verify_release.py rt880g-diag-0.0.1.bin [--sumas SHA256SUMS] [--firma SHA256SUMS.sig]

1. La imagen: 251 904 bytes (246 bloques de 1024), pila en la RAM del AT32F423 y arranque dentro de la flash de la
   aplicación, en modo Thumb. Es lo que mira el cargador de Radtel... que no mira nada: por eso se mira aquí.
2. Su SHA-256 está en SHA256SUMS (si se da).
3. SHA256SUMS lleva la firma Ed25519 de EA7JRS (si se da la firma): `ssh-keygen -Y verify` con keys/allowed_signers.

Solo usa la biblioteca de Python y, para la firma, ssh-keygen de OpenSSH. No carga nada en la radio.
"""
import argparse, hashlib, os, struct, subprocess, sys

TAMANO = 246 * 1024             # lo que espera el cargador: 251 904 bytes
FLASH0, FLASH1 = 0x08000000, 0x08040000
RAM0, RAM1 = 0x20000000, 0x20000000 + 48 * 1024
APP0 = 0x08002800               # el cargador de Radtel ocupa los 10 KB de 0x08000000; la aplicación empieza aquí
ESPACIO = "rt880g"              # espacio de nombres de la firma (ssh-keygen -n)
FIRMANTE = "EA7JRS"
RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def imagen(datos):
    """Lista de fallos de la imagen (vacía si está bien)."""
    f = []
    if len(datos) != TAMANO:
        f.append("tamaño %d bytes; el cargador espera %d (246 bloques)" % (len(datos), TAMANO))
    if len(datos) < 8:
        return f + ["sin tabla de vectores"]
    sp, reset = struct.unpack_from("<II", datos, 0)
    if not (RAM0 < sp < RAM1) or sp & 7:
        f.append("pila inicial 0x%08X fuera de la RAM (0x%08X..0x%08X), sin alinear a 8, o en el final justo, "
                 "con la que el cargador de Radtel no arranca la aplicación" % (sp, RAM0, RAM1 - 8))
    if not reset & 1:
        f.append("arranque 0x%08X sin el bit Thumb" % reset)
    r = reset & ~1
    if not (APP0 <= r < FLASH1) or r - APP0 >= len(datos):
        f.append("arranque 0x%08X fuera de la imagen" % reset)
    elif datos[r - APP0:r - APP0 + 4] == b"\xff\xff\xff\xff":
        f.append("el arranque cae en flash vacía")
    if datos[:1024] == b"\xff" * 1024:
        f.append("el primer bloque está vacío")
    return f


def sumas(ruta_sumas, nombre, sha):
    for linea in open(ruta_sumas, encoding="utf-8"):
        p = linea.split()
        if len(p) == 2 and p[1].lstrip("*") == nombre:
            return None if p[0].lower() == sha else "el SHA-256 no coincide con el de %s" % os.path.basename(ruta_sumas)
    return "%s no está en %s" % (nombre, os.path.basename(ruta_sumas))


def firma(ruta_sumas, ruta_firma, firmantes):
    if not os.path.exists(firmantes):
        return "no hay clave pública (%s)" % firmantes
    with open(ruta_sumas, "rb") as e:
        r = subprocess.run(["ssh-keygen", "-Y", "verify", "-f", firmantes, "-I", FIRMANTE, "-n", ESPACIO, "-s", ruta_firma],
                           stdin=e, capture_output=True, text=True)
    return None if r.returncode == 0 else "firma no válida: " + (r.stderr or r.stdout).strip()


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    a.add_argument("bin")
    a.add_argument("--sumas", help="SHA256SUMS de la release")
    a.add_argument("--firma", help="SHA256SUMS.sig de la release")
    a.add_argument("--claves", default=os.path.join(RAIZ, "keys", "allowed_signers"))
    o = a.parse_args(argv)
    datos = open(o.bin, "rb").read()
    sha = hashlib.sha256(datos).hexdigest()
    print("%s  %s" % (sha, os.path.basename(o.bin)))
    fallos = imagen(datos)
    if o.sumas:
        e = sumas(o.sumas, os.path.basename(o.bin), sha)
        if e:
            fallos.append(e)
    if o.firma:
        if not o.sumas:
            fallos.append("la firma es de SHA256SUMS: falta --sumas")
        else:
            e = firma(o.sumas, o.firma, o.claves)
            if e:
                fallos.append(e)
    for e in fallos:
        print("FALLO: " + e)
    if fallos:
        print("No cargar esta imagen.")
        return 1
    print("Imagen correcta%s." % (" y firmada por " + FIRMANTE if o.firma else (", SHA-256 comprobado" if o.sumas else "")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
