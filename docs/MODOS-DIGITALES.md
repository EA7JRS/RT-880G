# Modos digitales: qué cabe en la radio y qué va por PC

Revisados [WSJT-X](https://github.com/WSJTX/wsjtx) (`967c85a`) y [fldigi](https://github.com/w1hkj/fldigi) (`61b97f4`). Ambos son **GPL-3, compatibles** con este proyecto: se puede adaptar código conservando su autoría.

## Límites

- 48 KB de RAM en total.
- El audio recibido **llega al MCU por PA5**: medido en la radio el 2026-12-29 con el BK4819 ([ficha 10](drivers/10-audio-dsp.md)). Falta medirlo con el SI4732 (onda corta), que es lo que necesitan RTTY y NAVTEX.
- La TX es FM; la SSB del SI4732 es solo recepción.

## Reparto

| Modo | ¿En la radio? | Motivo |
|---|---|---|
| APRS 1200, FX.25, IL2P | **sí** | CMX868 + `aprs-core` |
| APRS a 300 bd (onda corta, solo RX) y APRS FSK 4800 y 9600 (trackers APRS LoRa+, G3RUH) | **sí**, si se confirma PA5 y, para emitir, un camino al modulador sin el del micrófono | 300 bd y FSK: decodificadores propios (`afsk300` y el motor de señal débil, `afsk12`). Ya [conectados a la lógica](MANEJO.md#el-módem-del-modo-aprs) |
| DSC de VHF | **sí**, RX | modo V.23 del CMX868 |
| QAM-16 a 2400 bps (V.22 bis) | el CMX868 lo trae; **no se usará para APRS** | ver abajo |
| CW, SAME, DSC, 406 MHz, POCSAG, FLEX, SSTV, DTMF | si se confirma PA5 | **ya importados de WAVE-X+**, probados en PC ([núcleo](../core/README.md)) |
| RTTY, NAVTEX | posible si se confirma PA5 | FSK lenta; la señal llega por el SI4732 en onda corta |
| WEFAX | no en pantalla completa | una imagen no cabe en la RAM. Ya existe el proyecto Wefax |
| FT8, FT4, JT65, WSPR | **no**: por PC | WSJT-X guarda 180 000 muestras por periodo de FT8, unos 360 KB en 16 bits |
| Olivia, MT63, PSK, THOR… | no: por PC | fldigi ya lo hace bien |

## QAM: qué aporta

Fuente: I. Hernáez Rioja, *Procesado de señal en comunicaciones*, tema 3, «Modulación QAM»; y la hoja del CMX868.

El CMX868 ya incluye un módem **V.22 bis**: QAM-16, 2400 bps a 600 baudios, con portadoras de 1200 y 2400 Hz, ecualizador adaptativo y recuperación de portadora. No habría que programar el demodulador.

**No sustituye al AFSK 1200 del APRS:**

- Ninguna estación, digipeater o iGate APRS lo entendería. Las normas de aire son las mismas en todo el ecosistema.
- La información va en amplitud **y** fase: tolera peor el ruido y la distorsión del canal que el AFSK. Está pensado para línea telefónica, y aquí hay énfasis, limitador y desvanecimientos.
- Necesita entrenar el ecualizador antes de los datos. En paquetes cortos, ese tiempo se come parte de la ventaja.

Queda como **experimento** entre dos radios propias, después de la puerta P3. Su aleatorizador es público y sirve para sincronizar; no es un cifrado.

**Lo que sí se aprovecha** es el detector de energía del tema (apartado 3.6), que cabe en una línea de coma fija:

`p[n] = c · p[n−1] + (1 − c) · x[n]²`

Con `c` cercano a 1 promedia más; con `c` menor responde antes. Vale para el umbral del decodificador de CW si se confirma PA5. En APRS no hace falta: el CMX868 ya da la detección en el bit 10 de `$E6`.

## Qué aprovecharemos

**De fldigi: el decodificador de CW** (Dave Freese W1HKJ, Mauri Niininen AG1LE y Lawrence Glaister VE7IT). Tres ideas adaptables a coma fija:

1. Dos umbrales con histéresis, calculados con el ruido y el pico de la señal.
2. Velocidad deducida de parejas punto-raya, que funciona sin conocerla de antemano.
3. Comparación del carácter con una tabla de patrones ideales, más tolerante con manipulación irregular.

`aprs-core` tiene el manipulador y el filtro de CW, pero no un decodificador. **WAVE-X+ sí lo tiene** (`analog.c`) y es el que se ha importado: aguanta un ±4 % de error de reloj. Estas ideas quedan como mejoras suyas, y su sitio natural es `aprs-core`.

**De WSJT-X y fldigi: que la radio se entienda con ellos.** Los dos controlan el equipo mediante Hamlib:

- Emular por el puerto serie un modelo que Hamlib ya conozca, con el motor `rc_cat` del ecosistema: frecuencia, modo y S-meter.
- Audio por la toma de altavoz. La radio serviría como **receptor de onda corta para FT8, NAVTEX o WEFAX** con el PC decodificando.
- El control por CAT no podrá activar la TX salvo permiso expreso en el menú.
