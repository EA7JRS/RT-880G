# RT-880G · capa de placa / drivers (estructura)

La capa `board/` separa el núcleo portable (`aprs-core`, probado en PC) del hardware real. Aquí van los drivers del AT32F423 y de los chips del RT-880G. **Zonas intocables**: bootloader de Radtel y calibración de fábrica (ver `docs/HARDWARE.md`).

> Material de referencia recopilado por Manuel (2026-12-24). Los datasheets aún no se han leído en detalle; se catalogan por su función. ATS-Mini es ESP32/Arduino: referencia de lógica SI4732, **no** port directo.

## 1 · HAL / BSP (AT32F423, Cortex-M4)
- **Fuente**: librería oficial *AT32F423 Firmware Library* (CMSIS CM4, device_support, `startup/gcc` + linker, drivers de periférico) → importar el subconjunto necesario a `board/at32f423/`.
- **Ref**: `AT32F423.pdf` (datasheet), `AT32F423_Errata_Sheet` (erratas a tener en cuenta).
- **Periféricos a traer**: GPIO, SPI, I2C, USART, ADC, TMR, DMA, USB (device, para el bootloader/VCP), CRC, FLASH.
- **Reloj**: 150 MHz (HEXT + PLL); confirmar cristal con el pinmap real.
- Estado: **librería disponible, por importar y adaptar** (no vendorizada aún; son 40 MB, se trae solo lo usado).

## 2 · BK4819 — radio FM (TX/RX analógico, SPI)
- **Ref**: `BK4819.pdf` / `BK4819_1.PDF`; código de referencia: OEFW del RT-890 y firmwares UV-K5 (registros BK4819).
- Funciones: sintonía, FM TX/RX, squelch, CTCSS/DCS, AFC, S-meter (RSSI), AFSK/FSK para APRS.
- Estado: **por escribir** (`board/bk4819.*`).

## 3 · SI4732 — receptor DSP (AM/SSB/LSB/USB/FM/RDS, I2C)
- **Ref**: `SI4732-A10.PDF`; **ATS-Mini** (manejo de bandas/modos, SSB patch) y la librería PU2CLR SI4735 como guía de port.
- Funciones: AM/SSB/onda corta, banda aérea (AM), VOR, FM comercial con **RDS/EON**, ancho de banda, AGC, carga del *patch* SSB.
- Estado: **por escribir/portar** (`board/si4732.*`).

## 4 · Pantalla TFT 2.4" (~320×240, SPI)
- Controlador por confirmar en el equipo real (ST7789 / ILI9341). Framebuffer para la GUI táctica.
- Estado: **por escribir** (`board/tft.*`).

## 5 · Placa secundaria, GPS y teclado
- **Bus interno** MCU ↔ placa secundaria (SI4732/GPS/APRS); protocolo por confirmar con el pinmap de nicsure.
- **GPS** por UART (NMEA). **Teclas laterales por ADC** compartidas con la RX de datos APRS → **prioridad por software**.
- Estado: **por escribir** (`board/gps.*`, `board/keys.*`, `board/secondary_bus.*`).

## 6 · Audio / glue con el núcleo
- Camino de audio BK4819/SI4732 → `aprs-core` (adsp: filtros/DSP, CW) → altavoz. Muestreo y buffers por definir.

## 7 · Arranque / flash / firma
- Respetar la cabecera/empaquetado del **bootloader de Radtel** (carga `.bin` por USB). Firma **Ed25519 EA7JRS** + verificación (`tools/`). **No** tocar bootloader ni calibración.

## Lo que falta / pendiente de confirmar
- **Pinmap completo** (GPIO/SPI/I2C/UART/ADC) — de la ingeniería inversa de nicsure (RT-880/880G) + verificación en el equipo.
- **Controlador exacto de la TFT** y su orientación.
- **Formato de cabecera del bootloader** de Radtel para empaquetar el `.bin`.
- **Protocolo del bus interno** a la placa secundaria.
- Pines **SWD** para recuperación ante bricking.
