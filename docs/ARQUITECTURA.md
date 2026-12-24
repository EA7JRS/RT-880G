# RT-880G · arquitectura (por capas)

## 1 · Núcleo portable (C puro, sin HW, probado en PC) — fuente única del ecosistema
Idéntico y compartido con tracker/iGate/DM-32/app/sat-aprs, con los mismos vectores de `SelfTest`:
- **APRS** (normas): Mic-E con estado/emergencia (grafía APRS 1.0.1), PHG/PHGR/DFS, `!DAO!`, telemetría base-91, objetos/ítems, terceros, AX.25/KISS, reglas (New-N, dedup, boletines).
- **Filtros/DSP**: paso-banda CW + ZIN, notch adaptativo, reductor de ruido, blanker.
- **CW**: keyer iámbico A/B + decodificador.
- **CAT**: motor `rc_cat` del repo del Rotor (CI-V, Yaesu texto/5 bytes, Kenwood/Elecraft, Hamlib).
- **S-meter**: la misma escala IARU de color y `SMeterBar` del ecosistema.
- Geodesia/WMM, astro/propagación.

> **Filtros, decodificadores y demoduladores**: por ahora se copian sin cambios de WAVE-X+, con el commit y las sumas anotados y comprobados en cada cambio ([detalle](../core/README.md)). Cuando `aprs-core` los tenga todos, pasarán al submódulo.

> Fuente única de verdad: el núcleo se trae por submódulo de [`aprs-core`](https://github.com/EA7JRS/aprs-core), no por copias, para que un cambio de norma se propague sin divergencias. El submódulo está por añadir.

## 2 · Capa de placa / HAL (AT32F423)
Relojes, SPI/I2C, UART del GPS, C-BUS del módem APRS, ADC de teclas laterales y batería, TFT por bandas (no cabe un framebuffer completo), control BK4819 y SI4732, GPS, arranque compatible con el bootloader.

## 3 · GUI táctica
Tema #131A22 · verde #3CE68A · cian #28B5E1 · ámbar #FFB347 · Share Tech Mono. Ver `gui/README.md`.

## 4 · Firma / empaquetado
Ed25519 EA7JRS + `tools/verify_release.py` + instalador web; carga del `.bin` por el protocolo de Radtel (sin cabecera ni firma propia); regiones intocables (bootloader, calibración).
