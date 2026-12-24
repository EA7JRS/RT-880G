# RT-880G · firmware EA7JRS

Firmware alternativo de código abierto (**GPL-3.0-or-later**) para el transceptor portátil **Radtel RT-880G**, mantenido por **Manuel — EA7JRS**. Parte del ecosistema [APRS LoRa+](https://github.com/EA7JRS): comparte normas, formatos, filtros/DSP, CW, CAT y S-meter con el tracker, el iGate, el DM-32/WAVE-X+, la app Android y S.A.T.-APRS+, **sin divergencias entre equipos**.

> Proyecto en fase de arranque (scaffold). Nada se prueba en el aire hasta validarlo en el equipo real. No se toca el bootloader ni la calibración de fábrica.

## Hardware

- **MCU**: Artery **AT32F423** (ARM Cortex-M4 @ 150 MHz; toolchain tipo STM32 / GCC).
- **Radio FM**: Beken **BK4819** (TX/RX analógico).
- **Receptor DSP**: Silicon Labs **SI4732** (AM/SSB/onda corta, banda aérea, VOR, RDS/EON en FM comercial).
- **Pantalla**: TFT color 2,4″ (≈320×240, SPI).
- **Más**: GPS + APRS (placa secundaria por bus interno), 10 W VHF/UHF, carga USB-C, bootloader que acepta `.bin` por el cable (sin abrir la radio).

Detalle y riesgos en [`docs/HARDWARE.md`](docs/HARDWARE.md).

## Qué hará

Emisora completa: **FM / AM / LSB / USB / CW / APRS**, selección de bandas, VFO/MR, satélite con Doppler, brújula GPS, banda aérea y marina, **SAME**, **EPIRB 406**, **VOR**, **DSC / LSD**, radio comercial con **RDS/EON**, y casi todo lo portable del DM-32/WAVE-X+. Interfaz táctica en tres pantallas (Operación · Menú · Receptor DSP) y un menú de ajustes agrupado y en orden alfabético con búsqueda rápida. Arquitectura en [`docs/ARQUITECTURA.md`](docs/ARQUITECTURA.md).

## Firma y verificación

Cada *release* lleva la firma **Ed25519** de EA7JRS y su verificación (`tools/verify_release.py`), más el empaquetado que exige el gestor de arranque de Radtel. El *About* en pantalla **no** incluye QR de donativo (decisión de Manuel, 2026-12-24).

## Donativos

Si este trabajo te resulta útil: [paypal.me/ea7jrs](https://paypal.me/ea7jrs)

## Licencia

GPL-3.0-or-later. `Copyright (C) 2026 Manuel - EA7JRS`. Véase [`LICENSE`](LICENSE).
