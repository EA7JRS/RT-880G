# Cambios

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

## Inédito (emisora, sin unir aún a una release)

Avisos de recepción APRS, al estilo de los Yaesu (FT5D / FTM-400), con las mismas normas y grafía que el DM-32 / WAVE-X+, la app Android y los trackers. Ver [MANEJO](docs/MANEJO.md#avisos-de-lo-que-se-oye).

- **Favourite ringer** (CALL RINGER): aviso al oír una estación favorita.
- **Range ringer** (RNG RINGER): aviso cuando cualquier estación entra en un radio en km (0 lo apaga); una vez, y reavisa al reentrar.
- **Voice Alert**: baliza con el subtono CTCSS de la región IARU (R1 136,5 Hz, R2 100,0 Hz, R3 a elegir) y aviso de las estaciones oídas con ese tono (alcance simplex de voz). En 144,800 MHz en la Región 1.
- **Tarjeta emergente de RX** (Pop-up card): tarjeta coloreada por clase (posición verde, objeto ámbar, meteorología cian, mensaje azul; la emergencia, su ventana roja) sobre cualquier pantalla, con duración Off / 3 / 5 / 10 s / Hold.
- Interno: la versión del fichero de ajustes pasa a 13 y el hueco de ajustes en NOR crece de 256 a 512 B (el anillo sigue en sus 8 sectores); el config viejo se reinicia una vez al actualizar. Comprobado en el PC (126 751 + 4 372 pruebas); **sin probar en la radio**.

## 0.0.1 (preliminar)

Primera versión que se carga en la radio: el **diagnóstico solo de recepción** (`diag/`). Notas: [`docs/releases/v0.0.1.md`](docs/releases/v0.0.1.md).

- Informe del hardware por el cable, barras de colores, recepción en FM con altavoz y captura de audio para la prueba de PA5. No puede transmitir ni escribir la flash.
- `tools/verify_release.py`: comprueba la imagen (tamaño, vectores), el SHA-256 y la firma Ed25519 antes de cargar; `tools/firmar_release.sh` firma una release; `.github/workflows/release.yml` adjunta la imagen, el ELF y las sumas al publicarla.
- `VERSION` (0.0.1); fuera de una release, la imagen lleva el commit detrás (`0.0.1-dev+abc1234`).
- Compilación reproducible.
- Sin probar en una radio. La emisora (núcleo de señal, pantallas, APRS, CW…) sigue probada solo en el PC y sin unir a la placa.
