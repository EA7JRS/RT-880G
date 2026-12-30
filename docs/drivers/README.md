# Documentación técnica de drivers · RT-880G

Una ficha por driver. Se escribe **antes** que el código y se actualiza con cada medida en el equipo real.

| Ficha | Contenido | Estado de los datos |
|---|---|---|
| [01 · MCU AT32F423](01-mcu-at32f423.md) | reloj, memoria, periféricos, mapa de pines | sólido; contrastado con la hoja 2.03, el manual 2.04 y las erratas 2.0.6 |
| [02 · BK4819](02-bk4819.md) | transceptor FM/AM: bus, registros, recepción, tonos | sólido, faltan medidas |
| [03 · Rutas RF, TX y calibración](03-rf-rutas-calibracion.md) | relé, filtros, potencia, calibración de fábrica | sólido en estructura |
| [04 · SI4732](04-si4732.md) | onda corta, SSB, FM comercial y RDS | sólido; falta el pin de reset |
| [05 · CMX868](05-cmx868.md) | módem APRS por C-BUS | sólido; dos variantes de placa |
| [06 · Pantalla ST7789](06-pantalla-st7789.md) | TFT 240×320 y ruido hacia la radio | sólido; contrastado con la hoja del ST7789VW 1.0 |
| [07 · Flash W25Q32](07-flash-w25q32.md) | canales, calibración y ajustes | sólido; W25Q32JV-IQ en la radio de Manuel |
| [08 · GPS](08-gps.md) | UART, NMEA, validez de la posición | módulo documentado; falta confirmarlo en la placa |
| [09 · Teclado, PTT y batería](09-teclado-ptt-bateria.md) | matriz, ADC, umbrales | sólido |
| [10 · Audio y DSP](10-audio-dsp.md) | camino del audio, PA5 | PA5 medido en la radio; camino completo por el esquema; filtros y salida **por medir** |
| [11 · Arranque y carga](11-arranque-carga.md) | bootloader, protocolo, recuperación | sólido |
| [12 · Alimentación y carga](12-alimentacion-carga.md) | cargador USB-C, efectos en RX y TX | hoja completa; **modelo por confirmar** |

Normas: [toda la normativa](../normas/NORMATIVA.md), [bandas, FM y S-meter](../normas/BANDAS.md) [espurias y filtros externos](../normas/ESPURIAS.md) y [NMEA 0183](../normas/NMEA-0183.md). Pruebas: [línea base APRS](../pruebas/APRS-TNC-CD.md). [Modos digitales](../MODOS-DIGITALES.md): qué cabe en la radio. [Manual de fábrica](../MANUAL-FABRICA.md): especificaciones y funciones. [Desmontajes y medidas de terceros](../DESMONTAJES.md): chips, potencia y armónicos.

Los requisitos de calidad y cómo se comprueban están en [`../CALIDAD.md`](../CALIDAD.md).

## Grado de confianza

| Marca | Significado |
|---|---|
| **[A]** | Comprobado por nosotros en el binario de fábrica o en la hoja de datos del fabricante |
| **[B]** | Desensamblado o esquema documentado por un tercero, o dos fuentes independientes que coinciden |
| **[C]** | Una sola fuente, sin contrastar |
| **[H]** | Hipótesis: no se programa nada que dependa de ella sin medirla antes |

Lo medido en la RT-880G de Manuel (teclas, pantalla, chips que contestan, flash, PA5, reloj de 120 MHz) está en [COMPROBACIONES](../COMPROBACIONES.md) y se marca **[EA7JRS]** con fecha y método en cada ficha.

## ¿Valen para la 880G los datos de la 880?

Sí en lo que controla el firmware. **[A]** Comparando los binarios de fábrica:

- La versión 1.14 publicada para la RT-880 y la publicada para la RT-880G son **el mismo archivo** (SHA-256 `c073f3dd…db0f`).
- En la 1.12 solo cambian **2 bytes** de 251 904.

Esto no descarta diferencias de montaje (módulo GPS, variante de módem). Esas se detectan al arrancar.

## Contradicciones entre fuentes

| Tema | Fuentes | Resolución |
|---|---|---|
| Cristal del CMX868 | fagci anota 12,288 MHz; YaziAranea y fábrica programan 11,0592 | **11,0592 MHz [A]**: las versiones 1.12, 1.14, 1.15 y 1.16 escriben `$E0`=`0x1180`/`0x1140`. Se confirmará con tramas reales |
| PB9 | fábrica: habilita el GPS; fagci: reset del SI4732 («ajustar a tu placa») | **GPS [B]**. El reset del SI4732 queda por localizar |
| SPI de la pantalla | fábrica SPI3/AF6 modo 2; fagci SPI1/AF5 | Funcionan ambos sobre los mismos pines. La emisora usa **SPI3/AF6 en modo 0 a 30 MHz** con DMA (2026-12-30); queda medir el ruido |
| Límites de banda RX | fábrica 64/260/660/840 MHz; fagci 30/240/800 | **Los de fábrica [B]**: van ligados a la calibración |
| TX en 50 y 70 MHz | el selector tiene puertas hasta 260 MHz; el manual solo declara 18–32, 136–174 y 400–520 MHz | **Bloqueada**: un tercero midió −19 dBm en 50 MHz y el armónico a −1,7 dBc en 70 MHz ([medidas](../DESMONTAJES.md)) |
| Onda corta | el manual llega a 30 MHz; la hoja del SI4732 acaba en 26,1 y la AN332 de 2024 en 23 | **Seguro hasta 23 MHz**; el resto, si el chip lo acepta y la medida sale bien |
| ¿BK4819 o BK4829? | hoja recibida del BK4829; firmwares y esquema dicen BK4819 | **BK4819 [B]**: su cobertura coincide con el selector de fábrica y la del BK4829 no |
| Segundo BK4819 | se anuncia como doble receptor | El esquema V2 **no le da entrada de antena** (ficha 02) |
| Orden de los GPIO en `0x33` del BK4819 | manual de Beken: bit 6 = GPIO6; fábrica y esquema: bit 0 = GPIO6 (patilla 2) | **El de fábrica [A]**: cuadra con las siete patillas del esquema |

## Fuentes

- **F1** Firmware de fábrica Radtel 1.12, 1.14, 1.15 y 1.16 (copias en [RT880-flasher](https://github.com/rampa069/RT880-flasher) y [RT880-WebSerial-Firmware-Flasher](https://github.com/nicsure/RT880-WebSerial-Firmware-Flasher)).
- **F2** [YaziAranea/RT880-UV98-Rust-Firmware](https://github.com/YaziAranea/RT880-UV98-Rust-Firmware), commit `09fd8b1`, licencia MIT. Carpeta `research/`. Autor: YaziAranea y colaboradores.
- **F3** [fagci/rt880-fw](https://github.com/fagci/rt880-fw), commit `1ad12da`. **Sin licencia visible: se consultan hechos, no se copia código.**
- **F4** CML Microcircuits, CMX868, D/868/9 (enero de 2004).
- **F5** Skyworks (antes Silicon Labs), [hoja de datos SI4732-A10](https://atta.szlcsc.com/upload/public/pdf/source/20210612/48A862A402F2CEF593B5DD010C205F92.pdf) (Skyworks). La hoja de Silicon Labs del 9-10-2013 (3 páginas) es un resumen: no trae sensibilidad, tiempos ni órdenes.
- **F6** Artery AT32F423: hoja de datos 2.02 (octubre de 2023) y **2.03**, y **manual de referencia 2.04** (junio de 2025), la **hoja de erratas ES0010 2.0.6** (diciembre de 2026), los que pasó Manuel el 2026-12-30, con la guía AN0165 2.0.3 y la tabla de selección de Artery. Públicos en arterychip.com; no se suben.
- **F7** Esquema «RT880 V2», citado a través de F2 y F3. Desde el 2026-12-30 lo tenemos: F35.
- **F8** [ITU-R M.493-10](https://itu.int/dms_pubrec/itu-r/rec/m/R-REC-M.493-10-200005-S!!PDF-E.pdf), llamada selectiva digital.
- **F9** ATGM336H-5N, manual de usuario 1.3 (Hangzhou Zhongke Microelectronics).
- **F10** IARU Región 1, *VHF Handbook* 10.03, y planes de banda de las Regiones 1 y 3.
- **F11** Boletines públicos de NMEA 0183.
- **F12** WA8LMF, *TNC Test CD* 2.0.
- **F13** [Dire Wolf](https://github.com/wb2osz/direwolf), GPL-2 o posterior: compatible con nuestra GPL-3.
- **F14** [gpsd](https://github.com/ntpsec/gpsd), BSD-2: compatible, conservando su aviso.
- **F15** [EA7JRS/aprx](https://github.com/EA7JRS/aprx): lógica de digipeater y duplicados ya usada en el ecosistema.
- **F16** [WSJT-X](https://github.com/WSJTX/wsjtx) y [fldigi](https://github.com/w1hkj/fldigi), GPL-3.
- **F17** Beken BK4819 Rev. 1.0 (2018) y BK4829 V1.0 (mayo de 2023). Marcadas como confidenciales por el fabricante: **no se suben ni se reproducen**.
- **F18** Radtel, manual de usuario del RT-880G (V1.05, traducción de 2025). Resumen en [MANUAL-FABRICA](../MANUAL-FABRICA.md).
- **F19** [Orden TDF/732/2026](https://www.boe.es/buscar/act.php?id=BOE-A-2026-15661), Cuadro Nacional de Atribución de Frecuencias.
- **F20** ElectroBananas, vídeos EB016, EB017 y EB023 (2025). Resumen en [DESMONTAJES](../DESMONTAJES.md).
- **F21** rampa069, [manual de nicFW880](https://github.com/rampa069/nicfw880-manual), commit `997e3e4`, CC BY-SA 4.0, a partir de los avisos de nicsure. Resumen en [NICFW](../NICFW.md).
- **F22** Dmitriy R3MDG, vídeo y fotos del desmontaje de una RT-880 (mayo de 2025). Resumen en [DESMONTAJES](../DESMONTAJES.md).
- **F23** Omron, relé G6K, cat. K106-E1-11.
- **F24** Chipstar CS5090E, Rev. 1.0 (mayo de 2019).
- **F25** PUYA P25Q32SH, V1.4 (agosto de 2021) y V1.8 (octubre de 2023). Manda la V1.8.
- **F26** Skyworks AN332, *Si47xx Programming Guide*, revisión A (29 de octubre de 2024).
- **F27** Skyworks, [AN383](https://www.skyworksinc.com/-/media/Skyworks/SL/documents/public/application-notes/AN383.pdf), antenas y esquemas de la familia Si47xx. Describe el SI4735, que comparte el receptor.
- **F28** Rubén Sanz Sánchez, *Diseño e implementación de la etapa de recepción de un transpondedor lineal de HF a UHF*, trabajo fin de grado, ETSIT-UPM, enero de 2024.
- **F29** [pu2clr/SI4735](https://github.com/pu2clr/SI4735), commit `123eccc`, MIT salvo los parches SSB.
- **F30** [esp32-si4732/ats-mini](https://github.com/esp32-si4732/ats-mini), commit `a8c3fda`, MIT salvo los parches SSB.
- **F31** [Debate 73 de ats-mini](https://github.com/esp32-si4732/ats-mini/discussions/73), iniciado por G8PTN: desafinación al tocar la antena. Observaciones, casi sin medidas.
- **F32** Injoinic IP2323, V1.20 (julio de 2024).
- **F33** Sitronix ST7789VW, hoja de datos 1.0 (septiembre de 2017), la que pasó Manuel el 2026-12-30. No se sube.
- **F34** Beken, *BK4819 Registers*, REG-BK4819-E02 V1.1 (5 de mayo de 2022), 28 páginas; pasado por Manuel el 2026-12-30. Propiedad de Beken: no se sube ni se reproduce. **Su orden de bits en `0x33` no vale en esta placa** (ficha 02).
- **F35** Esquema «RT880 V2» (IDO-UV98BKLCDSCH, V2, 14-4-2025, 4 hojas: V/U, HF, control y carga); pasado por Manuel el 2026-12-30. Es de la UV-98, con la misma placa principal; la placa hija de la 880G (GPS, CMX868) y el SI4732 no salen. No se sube.

Los PDF, el audio de pruebas y los binarios de Radtel **no** se suben al repositorio: tienen su propio copyright.

## Documentos que faltan

1. Fotos de la placa hija de una **880G**: módulo GPS, CMX868 y su cristal. De la placa principal ya hay fotos de una 880.
