#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""El faro colgado detrás de la 1.16 de fábrica:  faro_fabrica.py RT-880-V1.16.bin salida.bin

Se queda con la tabla de vectores y la pila de fábrica (las que el cargador de Radtel ya arranca) y cambia solo el
vector de arranque para que salte al faro (diag/faro/faro.c con -DFARO_FABRICA), puesto en 0x0802F000, donde la 1.16
ya es relleno. El código de fábrica no llega a ejecutarse. Si así parpadean las luces y el faro solo no, el fallo
está en nuestra tabla de vectores o la pila; si tampoco, en los pines de las luces. La imagen que sale lleva el
firmware de Radtel: no se publica, se hace con la copia de cada uno."""
import hashlib, struct, sys

FABRICA = "eaef215cc7084dcd94281bbffb7ab6e2dd1e79ce135f01c90e3dbc691dd16bfc"     # 1.16 (250915)
CODIGO = 182160                     # bytes de la 1.16; el resto, ceros
DONDE = 0x0802F000 - 0x08002800     # el faro, en el relleno
# diag/build/faro-fabrica.bin (make -C diag); test_faro_fabrica comprueba que es el mismo
FARO = bytes.fromhex("72b600f001b800005d4b5e4dd3f8302842f02f0283b5c3f83028d3f830385a4b5a4f4ff40042c3f82828d3f8042822f40042c3f80428d3f80c2822f04042c3f80c28d3f8002822f0404242f08042c3f800284ff40062c3f82824d3f8042422f40062c3f80424d3f80c2422f44002c3f80c24d3f8002422f4400242f48002c3f800248022c3f81824d3f8042422f08002c3f80424d3f80c2422f44042c3f80c24d3f8002422f4404242f48042c3f800240822c3f82828d3f8042822f00802c3f80428d3f80c2822f0c002c3f80c28d3f8002822f0c00242f04002c3f800282c4a4ff48071c2f82814d2f8041421f48071c2f80414d2f80c1421f44031c2f80c14d2f8001421f4403141f48031c2f800144ff4007199615a6822f400725a60da6822f44022da601a6822f4402242f4802210201a6098625a6822f010025a60da6822f44072da601a6822f4407242f480721a6000224af6aa2c1646c5f800c00196019cbc4207d9d4074bbf99619962986298610132f1e7019c01340194f0e700bf0030024000300040000002407f1a060000100240")


def hacer(fab):
    if hashlib.sha256(fab).hexdigest() != FABRICA: raise SystemExit("no es la 1.16 de fábrica (rt880_copia.py radtel la saca del actualizador)")
    img = bytearray(fab[:CODIGO] + b"\xff" * (len(fab) - CODIGO))
    img[DONDE:DONDE + len(FARO)] = FARO
    struct.pack_into("<I", img, 4, 0x0802F001)          # vector de arranque → faro, en modo Thumb
    return bytes(img)


if __name__ == "__main__":
    if len(sys.argv) != 3: raise SystemExit(__doc__)
    img = hacer(open(sys.argv[1], "rb").read())
    open(sys.argv[2], "wb").write(img)
    print(f"{sys.argv[2]}: sha256 = {hashlib.sha256(img).hexdigest()}")
