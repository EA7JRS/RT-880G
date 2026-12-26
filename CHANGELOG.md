# Cambios

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

## 0.0.1 (preliminar)

Primera versión que se carga en la radio: el **diagnóstico solo de recepción** (`diag/`). Notas: [`docs/releases/v0.0.1.md`](docs/releases/v0.0.1.md).

- Informe del hardware por el cable, barras de colores, recepción en FM con altavoz y captura de audio para la prueba de PA5. No puede transmitir ni escribir la flash.
- `tools/verify_release.py`: comprueba la imagen (tamaño, vectores), el SHA-256 y la firma Ed25519 antes de cargar; `tools/firmar_release.sh` firma una release; `.github/workflows/release.yml` adjunta la imagen, el ELF y las sumas al publicarla.
- `VERSION` (0.0.1); fuera de una release, la imagen lleva el commit detrás (`0.0.1-dev+abc1234`).
- Compilación reproducible.
- Sin probar en una radio. La emisora (núcleo de señal, pantallas, APRS, CW…) sigue probada solo en el PC y sin unir a la placa.
