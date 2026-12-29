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
rampa069, RT880-flasher), con el cargador web de nicsure y con una captura USB de una carga buena del actualizador:
preparar (39 33 05 10) tres veces, borrar (39 33 05 55), los 246 bloques (57, desplazamiento de 16 bits, 1024 bytes,
suma), cada uno con su 06 y 0,2 s de pausa
(el actualizador 1.16 no manda trama final: tras el último bloque llegan dos 06). Suma: la de todos los bytes + 0x52, módulo 256 (0 en las primeras radios, con --semilla 0)."""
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


class Eco(CopyError):
    """Vuelve nuestra propia trama: la radio no está manejando la línea (no está en modo de carga o el cable no hace contacto)."""


class Rechazo(CopyError):
    """La radio contesta 87 a un bloque: hay que empezar de nuevo, como hace el actualizador."""


class Cargador:
    """Lo que hace el actualizador de Radtel 1.16, visto en una captura USB de una carga buena (2026-12-29):
    preparar tres veces (cada una con su 06; 0,17 s entre la 2.ª y la 3.ª), borrar (06 a los 3,3 s), y los 246 bloques
    con 0,2 s de pausa tras cada 06 (el 06 llega a los 0,115 s). Tras el último bloque llegan dos 06 y no hay trama final.
    Si un bloque da 87, se repite todo desde preparar. `port` como pyserial: write, read(n), con timeout corto."""

    def __init__(self, port, semilla=0x52, espera=5.0, avance=None, ver=None, pausa=0.2, intentos=5):
        self.port, self.s, self.espera, self.avance = port, semilla, espera, avance or (lambda n: None)
        self.ver, self.pausa, self.intentos = ver or (lambda t: None), pausa, intentos

    def leer(self, limite):
        b, fin = b"", time.monotonic() + limite
        while time.monotonic() < fin:
            r = self.port.read(1)
            if r:
                b += r
                if r[0] == ACK or len(b) >= 64: break
        return b

    def envia(self, t, que, limite=None):
        if self.port.write(t) != len(t): raise CopyError(f"{que}: el puerto no ha enviado la trama entera")
        r = self.leer(self.espera if limite is None else limite)
        if r != bytes([ACK]): self.ver(f"{que}: recibido {r.hex() or 'nada'}")
        if r.endswith(bytes([ACK])) and (len(r) == 1 or set(r[:-1]) <= {0, 0xFF}): return       # 06, quizá tras ruido
        if r and t.startswith(r[:5]):
            raise Eco(f"{que}: vuelve nuestra propia orden ({r[:5].hex()}): la radio no está en modo de carga, "
                      "o el cable no hace contacto")
        if r[-1:] == b"\x87": raise Rechazo(f"{que}: la radio lo rechaza (87)")
        # Otro byte suelto a un bloque (07 en la radio de Manuel, 2026-12-29, justo tras un 87): también es un rechazo; se
        # empieza otra vez desde preparar, como con el 87, en lugar de dejar la radio sin aplicación
        if que.startswith("bloque") and len(r) == 1: raise Rechazo(f"{que}: la radio contesta {r.hex()} en lugar de 06")
        # Callada a mitad de los bloques (radio de Manuel, 2026-12-29, tras un 87): el cargador sigue vivo; se espera y se
        # empieza otra vez. Si no contesta ni a preparar, el error de abajo dice que no está en modo de carga
        if que.startswith("bloque") and not r: raise Rechazo(f"{que}: la radio no contesta")
        raise CopyError(f"{que}: " + ("la radio no contesta" if not r else f"respuesta {r.hex()} en lugar de 06"))

    def una(self, img):
        for k in range(3):                                # preparar ×3, como el actualizador
            self.envia(preparar(self.s), "preparar", 1.0)
            time.sleep(0.006 if k == 0 else 0.17)
        self.envia(borrar(self.s), "borrar", 15)          # desde aquí la aplicación ya no está: hay que acabar
        for n in range(BLOQUES):
            time.sleep(self.pausa)
            d = n * BLOQUE
            self.envia(trama(0x57, d, img[d:d + BLOQUE], self.s), f"bloque {n + 1} de {BLOQUES}")
            self.avance(n + 1)
        return self.leer(2) == bytes([ACK])               # el segundo 06: hecho

    def carga(self, img):
        assert len(img) == BLOQUE * BLOQUES
        for v in range(1, self.intentos + 1):
            try:
                return self.una(img)
            except Rechazo as e:
                if v == self.intentos: raise CopyError(f"{e}; {v} intentos. Repite: la radio sigue en modo de carga")
                self.ver(f"{e}: empiezo otra vez ({v + 1} de {self.intentos})"); print(f"\n  {e}: empiezo otra vez")
                time.sleep(2)
                try: self.port.reset_input_buffer()
                except Exception: pass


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
    print("\nAntes, como dice el actualizador de Radtel: batería cargada y cable puesto; mantén la PTT pulsada y enciende\n"
          "la radio. Ya en modo de carga, escribe CARGAR. Tarda unos 85 s: no la toques ni muevas el cable. Si se corta,\n"
          "la radio no arranca, pero el cargador sigue: apágala, vuelve a encenderla con la PTT pulsada y repite.")
    if not o.si and input("\nEscribe CARGAR para seguir: ").strip() != "CARGAR": print("Cancelado."); return 1
    t0 = time.monotonic()
    port = serial_port(o.puerto); port.timeout = 0.05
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
