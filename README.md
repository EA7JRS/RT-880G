# RT-880G · firmware EA7JRS

Firmware alternativo de código abierto (**GPL-3.0-or-later**) para el transceptor portátil **Radtel RT-880G**, mantenido por **Manuel — EA7JRS**. Parte del ecosistema [APRS LoRa+](https://github.com/EA7JRS): comparte normas, formatos, filtros/DSP, CW, CAT y S-meter con el tracker, el iGate, el DM-32/WAVE-X+, la app Android y S.A.T.-APRS+, **sin divergencias entre equipos**.

> Proyecto en fase de arranque (scaffold). Nada se prueba en el aire hasta validarlo en el equipo real. No se toca el bootloader ni la calibración de fábrica.

## Hardware

- **MCU**: Artery **AT32F423** (ARM Cortex-M4 @ 150 MHz; toolchain tipo STM32 / GCC).
- **Radio FM**: Beken **BK4819** (TX/RX analógico; también AM de banda aérea en RX). La placa monta dos, pero solo uno tiene entrada de antena en el esquema conocido.
- **Receptor DSP**: Silicon Labs **SI4732** (solo RX: onda larga, media y corta, SSB, y FM comercial con RDS/EON).
- **Pantalla**: TFT color 2,4″ ST7789 (240×320, SPI).
- **Más**: GPS por UART y módem APRS CMX868 por C-BUS, 10 W VHF/UHF, carga USB-C, bootloader que acepta `.bin` por el cable (sin abrir la radio).

Resumen en [`docs/HARDWARE.md`](docs/HARDWARE.md), **ficha técnica de cada driver** en [`docs/drivers/`](docs/drivers/README.md) requisitos en [`docs/CALIDAD.md`](docs/CALIDAD.md) y [lecciones de nicFW880](docs/NICFW.md).

## Estado

Hay un primer programa: un [**diagnóstico solo de recepción**](docs/DIAGNOSTICO.md) que identifica los chips y comprueba si el audio llega al MCU. Probado en emulación, **sin probar en la radio**. Antes de cargar nada, [**copia de seguridad**](docs/COPIA.md).

## Qué hará

Emisora completa: **FM / AM / LSB / USB / CW / APRS**, selección de bandas, VFO/MR, satélite con Doppler, brújula GPS, banda aérea y marina, **SAME**, **EPIRB 406**, **VOR**, **DSC / LSD**, radio comercial con **RDS/EON**, y casi todo lo portable del DM-32/WAVE-X+. Interfaz táctica en tres pantallas (Operación · Menú · Receptor DSP) y un menú de ajustes agrupado y en orden alfabético con búsqueda rápida. Lleva un **SCOPE** como el del DM-32, y la radio comercial tiene su pantalla, con el RDS de la emisora y diez guardadas. Arquitectura en [`docs/ARQUITECTURA.md`](docs/ARQUITECTURA.md).

> Los filtros y decodificadores de WAVE-X+ ya están importados y probados en PC ([núcleo](core/README.md)), sin conectar aún a la radio. También la [**lógica de la emisora y sus pantallas**](emisora/README.md), el [**instalador web**](instalador/README.md), con la [hora del GPS y las balizas APRS](docs/BALIZAS.md). Cómo se maneja, el SCOPE y los doce grupos de ajustes: [MANEJO](docs/MANEJO.md). Qué filtro lleva cada modo y el ecualizador: [SONIDO](docs/SONIDO.md).
>
> LSB, USB y CW de onda corta son solo recepción. CW decodificado, SAME, EPIRB 406 y VOR dependen de poder llevar el audio al MCU, aún sin confirmar ([ficha 10](docs/drivers/10-audio-dsp.md)).

## Firma y verificación

Cada *release* llevará la firma **Ed25519** de EA7JRS y su verificación (`tools/verify_release.py`). El gestor de arranque de Radtel no comprueba firmas: la verificación la hace la herramienta antes de cargar. El *About* en pantalla **no** incluye QR de donativo (decisión de Manuel, 2026-12-24).

## Donativos

Si este trabajo te resulta útil: [paypal.me/ea7jrs](https://paypal.me/ea7jrs)

## Licencia

GPL-3.0-or-later. `Copyright (C) 2026 Manuel - EA7JRS`. Véase [`LICENSE`](LICENSE).
