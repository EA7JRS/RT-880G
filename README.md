# RT-880G · firmware EA7JRS

Firmware alternativo de código abierto (**GPL-3.0-or-later**) para el transceptor portátil **Radtel RT-880G**, mantenido por **Manuel — EA7JRS**. Parte del ecosistema [APRS LoRa+](https://github.com/EA7JRS): comparte normas, formatos, filtros/DSP, CW, CAT y S-meter con el tracker, el iGate, el DM-32/WAVE-X+, la app Android y S.A.T.-APRS+, **sin divergencias entre equipos**.

> Proyecto en fase de arranque. Nada se prueba en el aire hasta validarlo en el equipo real. No se toca el bootloader ni la calibración de fábrica.

## Hardware

- **MCU**: Artery **AT32F423** (ARM Cortex-M4 hasta 150 MHz; el firmware va a 120 MHz con el PLL, el máximo con la LDO en 1,2 V; toolchain GCC).
- **Radio FM**: Beken **BK4819** (TX/RX analógico; también AM de banda aérea en RX). La placa monta dos, pero solo uno tiene entrada de antena en el esquema conocido.
- **Receptor DSP**: Silicon Labs **SI4732** (solo RX: onda larga, media y corta, SSB, y FM comercial con RDS/EON).
- **Pantalla**: TFT color 2,4″ Sitronix ST7789VW (240×320, SPI).
- **Más**: GPS por UART y módem APRS CMX868 por C-BUS, 10 W VHF/UHF, carga USB-C, bootloader que acepta `.bin` por el cable (sin abrir la radio).

Resumen en [`docs/HARDWARE.md`](docs/HARDWARE.md), **ficha técnica de cada driver** en [`docs/drivers/`](docs/drivers/README.md) requisitos en [`docs/CALIDAD.md`](docs/CALIDAD.md), [**normativa**](docs/normas/NORMATIVA.md) a la que se sujeta [lecciones de nicFW880](docs/NICFW.md) y el [estudio para liberar RAM y flash](docs/ESTUDIO-MEMORIA.md).

## Estado

**Versión 0.0.6, preliminar, sin publicar** ([notas](docs/releases/v0.0.6.md), [cambios](CHANGELOG.md)). La primera pública será la **1.0.0**: [qué le falta](docs/CAMINO-1.0.md) y [notas en preparación](docs/releases/v1.0.0.md). **Manual de usuario:** [español](docs/manual/MANUAL-ES.md) · [English](docs/manual/MANUAL-EN.md). Hoy: la [**emisora en solo recepción**](radio/README.md), el [diagnóstico](docs/DIAGNOSTICO.md) y la [portadora de calibración](docs/CALIBRACION-CRISTAL.md). **La emisora no transmite**; guarda sus ajustes en la flash, solo en sus zonas y con la calibración protegida por el propio chip ([GUARDADO](docs/GUARDADO.md)). Antes de cargar nada, [**copia de seguridad**](docs/COPIA.md) y ensayo de vuelta a fábrica.

**Probado en la radio de Manuel (del 2026-12-29 al 2027-01-01)** — lista completa en [**COMPROBACIONES**](docs/COMPROBACIONES.md):

- Copia de la flash y vuelta a fábrica con nuestra herramienta de carga (`tools/rt880_carga.py`, la secuencia del actualizador de Radtel capturada por USB).
- El diagnóstico arranca (con la pila **por debajo** del final de la RAM: el cargador de Radtel no salta con `0x2000C000`), dibuja las barras en vertical y da el informe: los dos BK4819, el SI4732, la flash **Winbond W25Q32JV-IQ**, el GPS, la batería y las 16 teclas y las dos laterales.
- **PA5 recibe el audio del receptor**: el procesador oye lo que suena, así que CW, SAME, APRS por software, VOR y los demás decodificadores son posibles.
- **La emisora arranca en la radio** ([`radio/`](radio/README.md)): **solo recepción en FM**, con la emisión cerrada. Recibe en VHF y UHF con el silenciador de WAVE-X+ ajustado con el LBE-1420, la radio FM comercial suena (SI4732), y funcionan las laterales, SCAN, ARS y la luz.
- **Con la 0.0.3 (2026-12-30)**: **decodifica APRS 1200 en el procesador** (la baliza sale en la lista de estaciones), **guarda los ajustes en la flash** con la calibración protegida, y la pantalla va por SPI con DMA y se duerme y despierta bien.
- **Con la 0.0.5 (2026-12-31)**: la **pantalla nueva**, que se lee mejor; **CW y USB en 2 m**, con el receptor centrado y su propio paso fino, desde 10 Hz; y la radio FM comercial, seguida.
- **Con la 0.0.6 (2027-01-01)**: **la AM de banda aérea suena** (el programa apagaba el receptor por una comprobación que el chip no supera); cada **trama APRS sale por el cable**, con su forma y su nivel; el doble de RAM libre; y la batería y la base de carga, medidas.
- La AM se oye bien, con estaciones aeronáuticas recibidas, y la radio comercial suena bien y da el **RDS** (2027-01-01). **Probado en la radio el 2027-01-02:** la hora por RDS, los canales de 8,33 kHz (en pantalla y con su paso), ALLSTAR, MDC-1200, APRS en AX.25, FX.25 e IL2P desde un DM-32, y DIAG, que da lo mismo que la traza. Pendiente en la radio: oír un canal de 8,33 kHz activo, elegir entre *Auto* y *Factory*, la identificación de VOR y la portadora de calibración del cristal. Pasan en el PC o en la emulación.
- **TNC KISS por el cable** ([KISS](docs/KISS.md)): la radio como TNC de PinPoint APRS, APRSIS32, YAAC, Xastir o aprx, a 115200 Bd. Hoy en recepción; lo que manda el programa se recoge y no se emite hasta abrir la emisión. En la radio (2027-01-02), las tramas salen por el cable; falta verlas en PinPoint APRS.
- **MDC-1200** ([MDC1200](docs/MDC1200.md)): en FM de voz, la radio enseña la identificación (`MDC 6513 PTT start`) de los equipos profesionales que la mandan al pulsar. Probado con grabaciones reales y en la radio, con un DM-32 (2027-01-02).
- **La hora, también por RDS**: sin GPS, una emisora de FM con RDS pone el reloj. Sale en ámbar, y las balizas siguen queriendo la hora del GPS. Probado en la radio (2027-01-02).
- **AllStarLink desde el teclado**: la pantalla que compone las órdenes DTMF de un nodo, con las reglas de WAVE-X+. Hoy no emite: enseña lo que se mandaría. Probada en la radio (2027-01-02).
- **Herramientas de prueba** ([PLAN-RF](docs/pruebas/PLAN-RF.md)): `tools/traza.py` lee por el cable lo que mide la radio (y el DM-32 con WAVE-X+ a la vez) y lo resume; `tools/barrido.py` hace el barrido de nivel con un tinySA Ultra; `tools/aprs_oidas.py` cuenta las estaciones APRS oídas, en AX.25, FX.25 e IL2P, con nivel y distancia. En el PC, «el martillo» golpea la emisora al azar en cada cambio ([CALIDAD](docs/CALIDAD.md)).

## Qué hará

Emisora completa: **FM / AM / LSB / USB / CW / APRS** (con **Voice Alert**, timbre de favoritos y de proximidad y **tarjeta emergente** coloreada por clase, al estilo Yaesu), selección de bandas, VFO/MR, satélite con Doppler, brújula GPS, banda aérea y marina, **SAME**, **EPIRB 406**, **VOR**, **DSC / LSD**, radio comercial con **RDS/EON**, y casi todo lo portable del DM-32/WAVE-X+. Interfaz táctica en tres pantallas (Operación · Menú · Receptor DSP) y un menú de ajustes agrupado y en orden alfabético con búsqueda rápida. La radio comercial tiene su pantalla, con el RDS de la emisora y diez guardadas. Arquitectura en [`docs/ARQUITECTURA.md`](docs/ARQUITECTURA.md).

> Los filtros y decodificadores de WAVE-X+ ya están importados y probados en PC ([núcleo](core/README.md)), y en la radio ya van el APRS de 1200, el RDS y la identificación de VOR. También la [**lógica de la emisora y sus pantallas**](emisora/README.md) y el [**instalador web**](instalador/README.md), que carga el firmware por el cable (Chrome o Edge) además de los VOR, los símbolos y los satélites; y la [hora del GPS y las balizas APRS](docs/BALIZAS.md). Cómo se maneja y los doce grupos de ajustes: [MANEJO](docs/MANEJO.md). Qué filtro lleva cada modo y el ecualizador: [SONIDO](docs/SONIDO.md).
>
> LSB, USB y CW de onda corta son solo recepción. El audio llega al MCU por PA5 ([ficha 10](docs/drivers/10-audio-dsp.md)) y ya alimenta el APRS 1200 y la identificación de VOR; CW decodificado, SAME y EPIRB 406 irán por el mismo camino, cuando quepan en la RAM. El radial de VOR pide audio hasta 10 kHz, que en esta placa no llega.

## RT-880 sin GPS

Misma placa base que la RT-880G (procesador, los dos BK4819, SI4732, cargador de Radtel), sin GPS, módem CMX868 ni ANC en la placa hija ([DESMONTAJES](docs/DESMONTAJES.md)). La emisora debería funcionar sin la posición del GPS (al arrancar dice por el cable `GPS: no contesta`), pero **no se ha probado en una RT-880**. Antes, el diagnóstico y su informe.

## Firma y verificación

Cada *release* lleva `SHA256SUMS` y la firma **Ed25519** de EA7JRS (`SHA256SUMS.sig`, con [`tools/firmar_release.py`](tools/firmar_release.py)). Antes de cargar: `python3 tools/verify_release.py rt880g-radio-0.0.5.bin --sumas SHA256SUMS --firma SHA256SUMS.sig` comprueba la imagen, el SHA-256 y la firma (clave pública y su huella en [`keys/`](keys/README.md)). La compilación es reproducible. El gestor de arranque de Radtel no comprueba firmas: la verificación la hace la herramienta antes de cargar. El *About* en pantalla **no** incluye QR de donativo (decisión de Manuel, 2026-12-24).

## Donativos

Si este trabajo te resulta útil: [paypal.me/ea7jrs](https://paypal.me/ea7jrs)

## Licencia

GPL-3.0-or-later. `Copyright (C) 2026 Manuel - EA7JRS`. Véase [`LICENSE`](LICENSE).

El núcleo compartido viene de [WAVE-X+](https://github.com/EA7JRS/wavexplus), también de Manuel - EA7JRS. Conserva partes de WaveX, el firmware del que partió WAVE-X+, y de Dire Wolf; cada archivo lleva su aviso. Todo lo de terceros, en [AVISOS](AVISOS.md).
