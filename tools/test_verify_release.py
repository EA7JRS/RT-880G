#!/usr/bin/env python3
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
"""Pruebas de tools/verify_release.py y firmar_release.py: imagen buena y estropeada, sumas y firma (con una clave hecha aquí)."""
import hashlib, os, shutil, struct, subprocess, sys, tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_release as v
import firmar_release as fr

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
        # la clave de keys/allowed_signers: es la de EA7JRS y una firma de otra clave no vale
        real = os.path.join(raiz, "keys", "allowed_signers")
        campos = open(real, encoding="utf-8").read().split()
        V(campos[:2] == [v.FIRMANTE, 'namespaces="%s"' % v.ESPACIO] and campos[2] == "ssh-ed25519", "forma de keys/allowed_signers")
        pub = os.path.join(d, "ea7jrs.pub"); open(pub, "w").write(" ".join(campos[2:]) + "\n")
        h = subprocess.run(["ssh-keygen", "-lf", pub], capture_output=True, text=True).stdout
        V("SHA256:Q33+1QKLTAT9/a0BJQODQYWdYMya66GkkN5aeXzqdX8" in h, "huella de la clave de EA7JRS")
        # firmar_release.py
        c = os.path.join(d, "release"); os.mkdir(c)
        fbin = os.path.join(c, "rt880g-radio-0.0.1.bin"); open(fbin, "wb").write(buena)
        fs = os.path.join(c, "SHA256SUMS"); open(fs, "w", newline="\n").write("%s  rt880g-radio-0.0.1.bin\n" % sha)
        ar = ["--clave", k, "--claves", firm]
        V(fr.main(["--prueba"] + ar) == 0, "prueba de la clave")
        V(fr.main(["--prueba", "--clave", k, "--claves", real]) == 1, "otra clave no es la de EA7JRS")
        V(fr.main(["--prueba", "--clave", k + ".pub", "--claves", firm]) == 1, "la pública no firma")
        V(fr.main([c] + ar) == 0 and fr.main([c] + ar) == 0, "firma la carpeta, y otra vez")
        V(v.main([fbin, "--sumas", fs, "--firma", fs + ".sig", "--claves", firm]) == 0, "verify_release da por buena esa firma")
        V(v.main([fbin, "--sumas", fs, "--firma", fs + ".sig"]) == 1, "con la clave de EA7JRS, no")
        V(fr.main([c, "--clave", k, "--claves", real]) == 1 and not os.path.exists(fs + ".sig"), "con otra clave no deja firma")
        crlf = os.path.join(d, "crlf"); open(crlf, "wb").write(open(firm, "rb").read().replace(b"\n", b"\r\n"))
        V(fr.main([c, "--clave", k, "--claves", crlf]) == 0, "allowed_signers con fin de línea de Windows")
        os.remove(fs + ".sig")
        suelta = os.path.join(c, "rt880g-diag-0.0.1.bin"); open(suelta, "wb").write(buena)
        V(fr.main([c] + ar) == 1 and not os.path.exists(fs + ".sig"), "imagen que no está en las sumas")
        os.remove(suelta); open(fbin, "ab").write(b"x")
        V(fr.main([c] + ar) == 1 and not os.path.exists(fs + ".sig"), "imagen cambiada: no firma")
        os.remove(fbin); V(fr.main([c] + ar) == 1, "falta un archivo")
    print("verify_release y firmar_release: %d comprobaciones, 0 fallos" % n)
finally:
    shutil.rmtree(d)
