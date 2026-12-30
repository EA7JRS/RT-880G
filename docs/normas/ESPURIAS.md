<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Espurias del transmisor y filtros externos

Qué límite tienen los armónicos y demás espurias en las bandas de aficionado, cuánto le falta a la radio según las medidas
de fábrica, y **qué filtro externo hace falta** en cada banda. En el firmware: [`emisora/src/espurias.c`](../../emisora/src/espurias.c)
(`af_atenuacion_ddb`, `af_filtro_ddb`); para la CB, su propia norma en [CB27](../CB27.md).

## El límite

Reglamento de Radiocomunicaciones de la UIT, **apéndice 3** (revisión de la CMR-12), tabla I:

| Servicio | Atenuación mínima bajo la potencia | Con 10 W |
|---|---|---|
| Aficionados por debajo de 30 MHz (también banda lateral, sobre la PEP) | 43 + 10·log(P) dB o **50 dB**, lo que sea menos estricto | 50 dB |
| Desde 30 MHz (fila general) | 43 + 10·log(P) dB o 70 dBc, lo que sea menos estricto | 53 dB |

Anchuras de referencia: 1 kHz de 9 a 150 kHz, 10 kHz de 150 kHz a 30 MHz, 100 kHz de 30 MHz a 1 GHz y 1 MHz por encima.
Es el mínimo mundial; en Europa la referencia para las espurias es además la Recomendación ERC/REC 74-01 de la CEPT, y en
España lo que diga la licencia: **comprobarlas** antes de emitir. El firmware usa el apéndice 3.

## Lo que da la radio de fábrica y el filtro que falta

Medidas de un tercero con el firmware de fábrica ([DESMONTAJES](../DESMONTAJES.md)), 2.º armónico:

| Banda | Potencia medida | 2.º armónico | Pide | **Filtro externo** (a esa potencia) | Con 10 W |
|---|---|---|---|---|---|
| 17 m | 1,4 W | −20,7 dBc | 44,5 dB | **≥ 24 dB en 36 MHz** | ≥ 29 dB |
| 15 m | 1,8 W | −22 dBc | 45,6 dB | **≥ 24 dB en 42 MHz** | ≥ 28 dB |
| 12 m | 3,8 W | −26,2 dBc | 48,8 dB | **≥ 23 dB en 50 MHz** | ≥ 24 dB |
| 10 m | 3,5 W | −36,2 dBc | 48,4 dB | **≥ 13 dB en 56 MHz** | ≥ 14 dB |
| 2 m | 9,1 W | no se ve (suelo −60 dBc) | 52,6 dB | no hace falta (a confirmar con un analizador más fino) | — |
| 70 cm | 6,3 W (en 420 MHz) | −28,9 dBc | 51 dB | **≥ 23 dB en 860–880 MHz** | ≥ 24 dB |
| CB, 11 m | 2,8 W | −32,2 dBc | −54 dBm absolutos (EN 300 433) | **≥ 57 dB en 54 MHz** | ver [CB27](../CB27.md) |

Por debajo de 18 MHz la radio no emite, y 6 m y 4 m están bloqueados (sale más armónico que fundamental).

**La causa está en la placa**: un solo filtro paso bajo para todo el margen de 18 a 32 MHz ([ficha 03](../drivers/03-rf-rutas-calibracion.md#por-qué-hf-sale-sucia)). **El firmware no puede quitar un armónico**: sale de la etapa de potencia. Puede elegir la ruta de salida correcta, no
excitar el PA de más y limitar la potencia, pero eso apenas mueve los dBc. Los números de arriba son con un margen de
cero: conviene **al menos 10 dB más** por la dispersión entre radios, la temperatura y la antena.

## Los filtros

Un **paso bajo** entre el conector de antena de la radio y la antena, **uno por banda** (el de 10 m no corta lo bastante el
2.º armónico de 17 m, que cae en 36 MHz):

| Banda | Corte, aproximado | Rechazo mínimo recomendado | Notas |
|---|---|---|---|
| 17 m | 20 MHz | 35 dB en 36 MHz | Chebyshev o elíptico de 5 a 7 polos |
| 15 m | 23 MHz | 35 dB en 42 MHz | |
| 12 m | 26 MHz | 35 dB en 50 MHz | |
| 10 m | 30 MHz | 25 dB en 56 MHz | |
| 70 cm | 470 MHz | 35 dB en 860–880 MHz | sirve uno de tipo comercial para UHF |
| CB | 28 MHz | 70 dB en 54 MHz y en 108 MHz | elíptico, con un cero en 54 MHz; ver [CB27](../CB27.md) |

- Pérdida de inserción por debajo de 0,5 dB y que aguante al menos **10 W** continuos (la radio da hasta 10 W).
- Hay kits y filtros comerciales de paso bajo por banda para HF de baja potencia; cualquiera vale si cumple la tabla.
- **Se mide con el filtro puesto**, en carga de 50 Ω, con vatímetro y analizador: potencia, 2.º, 3.º y 4.º armónico y
  espurias hasta 1 GHz. El resultado se apunta en [COMPROBACIONES](../COMPROBACIONES.md).

Hasta que eso esté medido, esas bandas siguen como `TX UNTESTED` en el firmware. Cuando se abran, la emisora preguntará
antes de la primera emisión en cada una si el filtro está puesto.
