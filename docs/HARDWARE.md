# RT-880G · hardware

Resumen. El detalle, con fuentes y grado de confianza, está en [`drivers/`](drivers/README.md).

| Bloque | Componente | Conexión | Ficha |
|---|---|---|---|
| MCU | Artery AT32F423RCT7, 256 KiB flash, 48 KiB RAM; a 120 MHz con el PLL desde el HICK de 8 MHz (el máximo con la LDO en 1,2 V) | — | [01](drivers/01-mcu-at32f423.md) |
| Radio | Beken BK4819 ×2 (solo uno con antena de recepción; los dos pueden emitir) | 3 hilos | [02](drivers/02-bk4819.md), [03](drivers/03-rf-rutas-calibracion.md) |
| Receptor DSP | Skyworks SI4732-A10, solo RX, hasta 23 MHz seguros (26,1 según su hoja) y 64–108 MHz | I2C1 | [04](drivers/04-si4732.md) |
| Módem APRS | CML CMX868 (hay una segunda variante de placa) | C-BUS | [05](drivers/05-cmx868.md) |
| Pantalla | Sitronix ST7789VW, 240×320, RGB565 (`0x3A` = `0x55`) | SPI por programa (PB3, PB5); el SPI3 con DMA, apagado: dejó la pantalla en negro | [06](drivers/06-pantalla-st7789.md) |
| Flash externa | 4 MB: **Winbond W25Q32JV-IQ** en la RT-880G de Manuel; PUYA P25Q32SH en una RT-880 | SPI2 | [07](drivers/07-flash-w25q32.md) |
| GPS | módulo NMEA | USART2, solo RX | [08](drivers/08-gps.md) |
| Teclado, PTT y batería | matriz 4×4, PTT digital, laterales por ADC | GPIO / ADC1 | [09](drivers/09-teclado-ptt-bateria.md) |
| Conector lateral | altavoz, micrófono, PTT y detección externos (formato Motorola de 13 contactos) | analógico | [CONECTOR-LATERAL](CONECTOR-LATERAL.md) |
| Carga | por USB-C; CS5090E o IP2323, por identificar | — | [12](drivers/12-alimentacion-carga.md) |
| Audio | camino analógico; el procesador lo oye por **PA5** (ADC1_IN5 / DAC2_OUT), medido en la radio el 2026-12-29 | PA5, 12 kHz por DMA | [10](drivers/10-audio-dsp.md) |

## Documentos del fabricante

Contrastados con el firmware el 2026-12-30 ([fichas 01 y 06](drivers/README.md#fuentes)); los PDF no se suben:

- Artery AT32F423: hoja de datos **2.03**, manual de referencia **2.04**, hoja de erratas **ES0010 2.0.6** (ninguna errata afecta a lo que usa la emisora), guía de inicio AN0165 2.0.3 y tabla de selección.
- Sitronix ST7789VW: hoja de datos **1.0** (2017).
- Winbond W25Q32JV: hoja rev. I (2021).
- Beken BK4819: manual de registros **V1.1** (2022).
- Esquema de la placa principal, **V2** (abril de 2025), de la UV-98.

Dos antenas: la principal para toda la TX y la RX normal; la segunda solo para FM comercial y onda corta, media y larga. Especificaciones de fábrica: [MANUAL-FABRICA](MANUAL-FABRICA.md).

## Zonas intocables

- **Bootloader** de Radtel: primeros 10 KiB de la flash interna.
- **Calibración de fábrica**: comienzo de la flash externa.

## Correcciones respecto a la primera versión (2026-12-24)

- La banda aérea y VOR **no** van por el SI4732: no cubre 108–137 MHz.
- No hay «empaquetado» del bootloader: se envía el `.bin` tal cual.
- GPS, SI4732 y módem APRS se conectan **directamente al MCU**, no por un protocolo hacia una placa secundaria.
- No consta que las teclas por ADC choquen con la recepción APRS: el módem usa otro bus.
