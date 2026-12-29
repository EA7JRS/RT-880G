#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Carga una imagen en la RT-880G por el cargador de arranque de Radtel.

  rt880_carga.py cargar PUERTO imagen.bin [--sumas SHA256SUMS --firma SHA256SUMS.sig] [--sin-firma]

La radio, apagada y con el cable; se enciende con la PTT pulsada y se suelta. Solo carga:
  - una imagen de fábrica conocida (las de rt880_copia.py: 1.12 a 1.16), para volver a fábrica;
  - una release de EA7JRS con su SHA256SUMS y su firma (verify_release.py);
  - con --sin-firma, una imagen compilada por ti (por ejemplo el diagnóstico de la CI), tras comprobar su forma.
Antes de enviar nada pide escribir CARGAR. El cargador de Radtel no comprueba nada: por eso se comprueba aquí.

El protocolo es el de docs/drivers/11-arranque-carga.md, contrastado con el actualizador de Radtel (por la traducción de
rampa069, RT880-flasher) y con el cargador web de nicsure: preparar (39 33 05 10) hasta tener dos 06, borrar
(39 33 05 55), los 246 bloques (57, desplazamiento de 16 bits, 1024 bytes, suma), cada uno con su 06, y el final
(39 33 05 EE). Suma: la de todos los bytes + 0x52, módulo 256 (0 en las primeras radios, con --semilla 0)."""
import argparse, hashlib, os, sys, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_release as vr                  # noqa: E402
from rt880_copia import FACTORY, serial_port, CopyError     # noqa: E402

BLOQUE, BLOQUES = 1024, 246
ACK = 0x06


def trama(tipo, direccion, datos, semilla=0x52):
    t = bytes([tipo, (direccion >> 8) & 255, direccion & 255]) + bytes(datos)
    return t + bytes([(sum(t) + semilla) & 255])


def preparar(s): return trama(0x39, 0x3305, b"\x10", s)
def borrar(s): return trama(0x39, 0x3305, b"\x55", s)
def final(s): return trama(0x39, 0x3305, b"\xee", s)


def que_imagen(datos, sumas=None, firma=None, sin_firma=False):
    """(descripción, fallos). Solo se carga si no hay fallos."""
    fallos = vr.imagen(datos)
    sha = hashlib.sha256(datos).hexdigest()
    if sha in FACTORY: return "imagen de fábrica " + FACTORY[sha], fallos
    if sumas and firma: return "release de EA7JRS (sumas y firma: abajo)", fallos
    if sin_firma: return "imagen sin firmar (--sin-firma): compilada por ti", fallos
    return "imagen desconocida", fallos + ["no es de fábrica ni va firmada; si la has compilado tú, usa --sin-firma"]


class Cargador:
    """`port` como pyserial: write, read(n), close y timeout corto."""

    def __init__(self, port, semilla=0x52, espera=5.0, avance=None, llamada=60.0, ver=None):
        self.port, self.s, self.espera, self.avance, self.llamada = port, semilla, espera, avance or (lambda n: None), llamada
        self.ver = ver or (lambda t: None)

    def ack(self, limite=None):
        fin = time.monotonic() + (self.espera if limite is None else limite)
        while time.monotonic() < fin:
            r = self.port.read(1)
            if r: return r[0]
        return None

    def envia(self, t, que, limite=None):
        if self.port.write(t) != len(t): raise CopyError(f"{que}: el puerto no ha enviado la trama entera")
        r = self.ack(limite)
        if r != ACK:
            raise CopyError(f"{que}: " + ("la radio no contesta" if r is None else f"respuesta {r:02x} en lugar de 06"))

    def carga(self, img):
        assert len(img) == BLOQUE * BLOQUES
        # Preparar: se repite cada 0,2 s (como el actualizador) hasta que conteste, mientras se enciende la radio con la PTT:
        # el cargador puede escuchar solo un momento al encender. Hacen falta dos 06 seguidos (como nicsure).
        buenos, fin = 0, time.monotonic() + self.llamada
        while buenos < 2:
            if time.monotonic() > fin:
                raise CopyError("la radio no ha entrado en el modo de carga. Apágala y repite: con la herramienta ya esperando, "
                                "enciéndela con la PTT pulsada")
            self.port.write(preparar(self.s))
            r = self.ack(0.2)
            if r is not None:
                resto = self.port.read(64) or b""
                self.ver(f"recibido: {bytes([r]).hex()}{resto.hex()}")
            if r == ACK: buenos += 1
            elif r is not None and r not in (0, 0xFF): buenos = 0     # 00 / FF: ruido al encender

        self.envia(borrar(self.s), "borrar", 15)          # desde aquí la aplicación ya no está: hay que acabar
        for n in range(BLOQUES):
            d = n * BLOQUE
            self.envia(trama(0x57, d, img[d:d + BLOQUE], self.s), f"bloque {n + 1} de {BLOQUES}")
            self.avance(n + 1)
        self.port.write(final(self.s))
        return self.ack(2) == ACK                         # el actualizador no espera este 06; nicsure sí


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = a.add_subparsers(dest="c", required=True)
    c = sub.add_parser("cargar"); c.add_argument("puerto"); c.add_argument("imagen")
    c.add_argument("--sumas"); c.add_argument("--firma"); c.add_argument("--sin-firma", action="store_true")
    c.add_argument("--semilla", type=lambda x: int(x, 0), default=0x52, help="0x52 (de serie) o 0 en las primeras radios")
    c.add_argument("--ver", action="store_true", help="muestra lo que contesta la radio al llamarla")
    c.add_argument("--si", action="store_true", help=argparse.SUPPRESS)       # pruebas: no pregunta
    o = a.parse_args(argv)
    datos = open(o.imagen, "rb").read()
    sha = hashlib.sha256(datos).hexdigest()
    desc, fallos = que_imagen(datos, o.sumas, o.firma, o.sin_firma)
    if o.sumas or o.firma:
        if vr.main([o.imagen] + (["--sumas", o.sumas] if o.sumas else []) + (["--firma", o.firma] if o.firma else [])):
            fallos.append("la comprobación de la release ha fallado")
    print(f"{os.path.basename(o.imagen)}\n  sha256 = {sha}\n  {desc}")
    for f in fallos: print("FALLO: " + f)
    if fallos: print("No se carga."); return 1
    print("\nAntes: batería cargada y la radio APAGADA con el cable puesto.\n"
          "Durante la carga no la toques ni desenchufes el cable (unos 40 s). Si se corta: quita la batería,\n"
          "y repite: el cargador de arranque no se borra.")
    if not o.si and input("\nEscribe CARGAR para seguir: ").strip() != "CARGAR": print("Cancelado."); return 1
    t0 = time.monotonic()
    port = serial_port(o.puerto); port.timeout = 0.05
    print("\nAHORA: enciende la radio con la PTT pulsada (tienes 60 s); suéltala cuando empiecen los bloques.")
    try:
        ok = Cargador(port, o.semilla, avance=lambda n: print(f"\r  {n:3d} de {BLOQUES} bloques", end="", flush=True),
                      ver=(lambda t: print("  " + t)) if o.ver else None).carga(datos)
    finally:
        print(); port.close()
    print(f"Cargada en {time.monotonic() - t0:.0f} s{'' if ok else ' (sin confirmación final: si no arranca, repite)'}."
          " Apaga y enciende la radio normal.")
    return 0


if __name__ == "__main__":
    try: sys.exit(main())
    except CopyError as e: print(f"\nERROR: {e}"); sys.exit(1)
    except KeyboardInterrupt: print("\nCancelado."); sys.exit(1)
