# Modos digitales: qué cabe en la radio y qué va por PC

Revisados [WSJT-X](https://github.com/WSJTX/wsjtx) (`967c85a`) y [fldigi](https://github.com/w1hkj/fldigi) (`61b97f4`). Ambos son **GPL-3, compatibles** con este proyecto: se puede adaptar código conservando su autoría.

## Límites

- 48 KB de RAM en total.
- El audio recibido **aún no llega al MCU** de forma confirmada ([ficha 10](drivers/10-audio-dsp.md)).
- La TX es FM; la SSB del SI4732 es solo recepción.

## Reparto

| Modo | ¿En la radio? | Motivo |
|---|---|---|
| APRS 1200, FX.25, IL2P | **sí** | CMX868 + `aprs-core` |
| DSC de VHF | **sí**, RX | modo V.23 del CMX868 |
| CW, decodificar | si se confirma PA5 | cabe de sobra |
| RTTY, NAVTEX | posible si se confirma PA5 | FSK lenta; la señal llega por el SI4732 en onda corta |
| WEFAX | no en pantalla completa | una imagen no cabe en la RAM. Ya existe el proyecto Wefax |
| FT8, FT4, JT65, WSPR | **no**: por PC | WSJT-X guarda 180 000 muestras por periodo de FT8, unos 360 KB en 16 bits |
| Olivia, MT63, PSK, THOR… | no: por PC | fldigi ya lo hace bien |

## Qué aprovecharemos

**De fldigi: el decodificador de CW** (Dave Freese W1HKJ, Mauri Niininen AG1LE y Lawrence Glaister VE7IT). Tres ideas adaptables a coma fija:

1. Dos umbrales con histéresis, calculados con el ruido y el pico de la señal.
2. Velocidad deducida de parejas punto-raya, que funciona sin conocerla de antemano.
3. Comparación del carácter con una tabla de patrones ideales, más tolerante con manipulación irregular.

`aprs-core` tiene hoy el manipulador y el filtro de CW, **pero no un decodificador**, aunque su README lo menciona. El sitio natural es `aprs-core`, para que sirva igual en todos los equipos.

**De WSJT-X y fldigi: que la radio se entienda con ellos.** Los dos controlan el equipo mediante Hamlib:

- Emular por el puerto serie un modelo que Hamlib ya conozca, con el motor `rc_cat` del ecosistema: frecuencia, modo y S-meter.
- Audio por la toma de altavoz. La radio serviría como **receptor de onda corta para FT8, NAVTEX o WEFAX** con el PC decodificando.
- El control por CAT no podrá activar la TX salvo permiso expreso en el menú.
