#!/bin/sh
# Copyright (C) 2026 Manuel - EA7JRS
# SPDX-License-Identifier: GPL-3.0-or-later
# Firma el SHA256SUMS de una release con la clave Ed25519 de EA7JRS y sube la firma.
#   tools/firmar_release.sh v0.0.1 [~/.ssh/id_ed25519]
# Comprueba antes la imagen y las sumas que hizo la CI. Necesita gh y ssh-keygen.
set -eu
TAG=$1; CLAVE=${2:-$HOME/.ssh/id_ed25519}; V=${TAG#v}
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
gh release download "$TAG" --repo EA7JRS/RT-880G --dir "$D" --pattern SHA256SUMS --pattern "rt880g-diag-$V.bin"
python3 "$(dirname "$0")/verify_release.py" "$D/rt880g-diag-$V.bin" --sumas "$D/SHA256SUMS"
ssh-keygen -Y sign -f "$CLAVE" -n rt880g "$D/SHA256SUMS"
python3 "$(dirname "$0")/verify_release.py" "$D/rt880g-diag-$V.bin" --sumas "$D/SHA256SUMS" --firma "$D/SHA256SUMS.sig"
gh release upload "$TAG" "$D/SHA256SUMS.sig" --clobber --repo EA7JRS/RT-880G
echo "Firma subida a $TAG."
