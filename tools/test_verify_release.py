#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pruebas de tools/verify_release.py: imagen buena y estropeada, sumas y firma (con una clave hecha aquí)."""
import hashlib, os, shutil, struct, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_release as v

n = 0
def V(c, m):
    global n
    n += 1
    if not c:
        print("FALLO:", m); sys.exit(1)

d = tempfile.mkdtemp()
try:
    raiz = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    bin_ = os.path.join(raiz, "diag", "build", "rt880g-diag.bin")
    buena = open(bin_, "rb").read() if os.path.exists(bin_) else None
    if buena is None:                       # sin compilar: una imagen mínima con la misma forma
        buena = struct.pack("<II", 0x2000BFF8, 0x08002901) + b"\0" * 0x100 + b"\x70\x47" + b"\xff" * (v.TAMANO - 0x10A)
    V(v.imagen(buena) == [], "la imagen buena pasa: %s" % v.imagen(buena))
    V(v.imagen(buena[:-1]), "un byte de menos")
    V(v.imagen(buena + b"\xff"), "un byte de más")
    V(v.imagen(struct.pack("<I", 0x20010000) + buena[4:]), "pila fuera de la RAM")
    V(v.imagen(struct.pack("<I", 0x2000C000) + buena[4:]), "pila en el final justo: el cargador de Radtel no arranca")
    V(v.imagen(struct.pack("<I", 0x2000BFFC) + buena[4:]), "pila sin alinear a 8")
    V(v.imagen(struct.pack("<I", 0x200099C8) + buena[4:]) == [], "la pila de fábrica pasa")
    V(v.imagen(buena[:4] + struct.pack("<I", 0x08000100) + buena[8:]), "sin bit Thumb")
    V(v.imagen(buena[:4] + struct.pack("<I", 0x08040001) + buena[8:]), "arranque fuera")
    V(v.imagen(buena[:4] + struct.pack("<I", 0x08000101) + buena[8:]), "arranque dentro del cargador de Radtel (0x08000000-0x080027FF)")
    V(v.imagen(b"\xff" * v.TAMANO), "imagen borrada")
    ruta = os.path.join(d, "rt880g-diag-0.0.1.bin"); open(ruta, "wb").write(buena)
    sha = hashlib.sha256(buena).hexdigest()
    s = os.path.join(d, "SHA256SUMS"); open(s, "w").write("%s  rt880g-diag-0.0.1.bin\n" % sha)
    V(v.main([ruta, "--sumas", s]) == 0, "sumas bien")
    open(s, "w").write("%s  rt880g-diag-0.0.1.bin\n" % ("0" * 64))
    V(v.main([ruta, "--sumas", s]) == 1, "sumas mal")
    open(s, "w").write("%s  otra.bin\n" % sha)
    V(v.main([ruta, "--sumas", s]) == 1, "no está en las sumas")
    if shutil.which("ssh-keygen"):
        open(s, "w").write("%s  rt880g-diag-0.0.1.bin\n" % sha)
        k = os.path.join(d, "k")
        subprocess.run(["ssh-keygen", "-q", "-t", "ed25519", "-N", "", "-f", k], check=True)
        subprocess.run(["ssh-keygen", "-q", "-Y", "sign", "-f", k, "-n", v.ESPACIO, s], check=True, capture_output=True)
        firm = os.path.join(d, "allowed_signers")
        open(firm, "w").write("%s namespaces=\"%s\" %s\n" % (v.FIRMANTE, v.ESPACIO, open(k + ".pub").read().strip()))
        V(v.main([ruta, "--sumas", s, "--firma", s + ".sig", "--claves", firm]) == 0, "firma buena")
        open(s, "a").write("# cambiado\n")
        V(v.main([ruta, "--sumas", s, "--firma", s + ".sig", "--claves", firm]) == 1, "SHA256SUMS cambiado tras firmar")
        V(v.main([ruta, "--sumas", s, "--firma", s + ".sig", "--claves", os.path.join(d, "no")]) == 1, "sin clave pública")
    print("verify_release: %d comprobaciones, 0 fallos" % n)
finally:
    shutil.rmtree(d)
