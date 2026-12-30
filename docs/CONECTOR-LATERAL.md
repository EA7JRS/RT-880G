# Conector lateral de accesorios

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

Formato Motorola de 13 contactos, el pequeño («M3», GP328 Plus), con seis en uso. Etiquetas: [A] documento, [B] deducido, [H] hipótesis. **Nada de esto está medido en la radio.**

| Contacto | Señal | En la placa (esquema UV-98 V2, la misma placa principal) |
|---|---|---|
| 1 | EXT-SPK+ | `ESPK+`: **una** salida del amplificador LN4898, por 100 µF con 1 kΩ en paralelo [A] |
| 2 | EXT-SPK− | **No hay «altavoz −»** en el cable plano que va a la placa principal: será masa, o nada [B] |
| 4 | EXT-MIC+ | `EMIC+`, por el conmutador U505; con polarización de 3,3 V a través de 3,7 kΩ [A] |
| 5 | EXT-PTT | `PTTKEY`, a masa para activar; es la **misma línea** que la PTT de la radio (PB6) [A] |
| 6 | SELC | `SET-DET`, con 10 kΩ a 3,3 V: a masa, hay accesorio [A] |
| 7 | GND | Masa |
| 3, 8–13 | — | Sin uso. El cable plano no lleva más señales de accesorio [A] |

La numeración sale del dibujo del accesorio (fuente china, «MOTO-13») y cuadra con la del Motorola GP3xx. El esquema no enseña la plaquita del conector, así que falta comprobar qué señal llega a cada contacto.

## Qué hace el contacto 6

Lo hace la placa sola, sin el firmware. A masa: calla el altavoz interno (abre Q504 y Q505) y pasa la entrada de micrófono del interno al externo (U505). **Sin él a masa, el micrófono externo no entra.** En la UV-98 el procesador también lo lee (`EAR DET`, PB7); en la 880G ese pin lleva el audio del módem, y no consta que haya otro.

## Cable para Digirig (u otra interfaz de sonido)

| Radio | Digirig (TRRS) | Con qué |
|---|---|---|
| **1** | punta, RX | condensador en serie (1 µF) y atenuador: es salida de altavoz |
| 4 | anillo 1, TX | condensador en serie (1 µF, por la polarización) y atenuador: es entrada de micrófono |
| 5 | anillo 2, PTT | directo |
| 6 y 7 | manguito, masa | directo |
| 2 | **sin conectar** | |

El hilo [Radtel RT880/G cable](https://forum.digirig.net/t/radtel-rt880-g-cable/9882) del foro propone el contacto **2** para el audio. Sirve en un Motorola GP3x0, que tiene salida en puente; en esta placa, según el esquema, por el 2 no sale audio. En el hilo nadie confirma un cable que reciba bien, y un cable montado se quedaba transmitiendo por la radiofrecuencia que entraba: se arregló con **ferritas**.

Hay adaptadores GP328 con cinco hilos, sin el contacto 6 (uno del mismo hilo): hay que unirlo a masa.

**Antes de enchufar nada**, con un polímetro y la radio encendida:

1. Continuidad del 7 con el chasis, y del 2 con el 7.
2. Tensión continua en el 1 con audio sonando. En vacío puede haber varios voltios, por la resistencia de 1 kΩ.
3. Tensión en 4, 5 y 6 al aire: deben rondar 3,3 V.
4. Unir 6 con 7: el altavoz interno calla.

## Llave telegráfica

Vertical por el contacto 5, o palas iámbicas con un manipulador en el accesorio: [LLAVE-TELEGRAFICA](LLAVE-TELEGRAFICA.md).

## Con nuestro firmware

- **Recepción**: el audio sale por el contacto 1, con el nivel del mando de volumen y solo con el silenciador abierto. Para un decodificador del PC, *Squelch* a 0. En modo APRS sale sin los filtros del chip.
- **Emisión**: cerrada. El contacto 5 hace lo que la PTT superior: solo avisa.
- El **CMX868** va por dentro y no usa este conector.
- Para la v1.0: con la emisión abierta, la PTT externa entrará por la misma línea sin cambios, pero el firmware **no podrá distinguirla** de la de la radio. El tiempo máximo de emisión tiene que valer también para ella: un cable con radiofrecuencia puede dejarla pulsada.

## Fuentes

Esquema de la UV-98 V2 (abril de 2025), hoja 3: J502, U505, U510 y Q503–Q505. Dibujo «MOTO-13» del accesorio y «Motorola GP3xx Series Pin-Out», aportados por Manuel (2026-12-30; no se suben al repositorio).
