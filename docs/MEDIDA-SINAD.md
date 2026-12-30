<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Medida de la sensibilidad (SINAD)

Mide la sensibilidad del receptor de FM con un generador de RF calibrado, como se hace en un laboratorio. La radio
captura el audio del BK4819 por PA5 y el PC calcula el SINAD. Es la prueba que falta para cerrar la puerta P2
([CALIDAD](CALIDAD.md)).

## Qué es el SINAD

SINAD = (señal + ruido + distorsión) / (ruido + distorsión), en dB. El generador manda una portadora modulada con un
tono de 1 kHz. El programa quita ese tono del audio y compara lo que había con lo que queda. La **sensibilidad** es el
nivel de RF más bajo que da un SINAD dado:

| Criterio | SINAD | Ponderación | Quién lo usa |
|---|---|---|---|
| Fabricantes de radioaficionado | 12 dB | ninguna | los 0,22 µV (ancha) y 0,25 µV (estrecha) de la RT-880G |
| ETSI EN 300 086 (equipos profesionales) | 20 dB | psofométrica, UIT-T O.41 (`--psof`) | equipos de PMR |

## Material

- Generador de RF calibrado, con modulación FM y salida en dBm o µV, de 50 Ω.
- Cable con el conector de la RT-880G (SMA) y, si hace falta, un adaptador. Anotar la pérdida del cable en 145 y
  433 MHz: a esas frecuencias, un cable corto pierde menos de 0,5 dB.
- La radio con el **diagnóstico** cargado (`rt880g-diag.bin`), no la emisora: el diagnóstico es el que captura PA5.
- La batería cargada. Lejos del PC, del cable USB y de cargadores, que meten ruido.

> **Nunca** conectar a la toma de antena nada que pueda transmitir, ni la salida del generador por encima de 0 dBm.
> La RT-880G no emite con el diagnóstico.

## Ajustes del generador

| | Canal ancho (25 kHz) | Canal estrecho (12,5 kHz) |
|---|---|---|
| Frecuencia | la de la prueba, por ejemplo 145,500 MHz o 433,500 MHz | igual |
| Modulación | FM, tono de 1 kHz | igual |
| Desviación | ±3 kHz (60 % de ±5 kHz) | ±1,5 kHz (60 % de ±2,5 kHz) |
| Nivel para empezar | −60 dBm (224 µV) | igual |

El diagnóstico recibe hoy solo en **canal ancho** (registro `0x43` = 25 kHz). El estrecho queda para más adelante.

Conversión: dBm = 20·log₁₀(µV) − 107 en 50 Ω. 0,22 µV = −120,2 dBm; 0,25 µV = −119,0 dBm; 1 µV = −107 dBm.

## Pasos

1. Con la radio apagada, une la salida del generador a la toma de antena. Generador en −60 dBm, modulación encendida.
2. Enciende la radio con el diagnóstico cargado y lanza la medida, con la frecuencia del generador:
   ```
   py tools\rt880_diag.py sinad COM3 --hz 145500000 -n 10 -o sinad_-60.txt
   ```
   Hace 10 capturas de 0,26 s y da el SINAD de cada una y la media. A −60 dBm tiene que salir alto, de 30 dB o más.
   Si sale `RECORTE`, el audio satura: baja 10 dB el generador.
3. Baja el nivel del generador de 2 en 2 dB y repite el paso 2, hasta que la media baje de 12 dB.
4. Cerca de 12 dB, sube de 0,5 en 0,5 dB hasta el primer nivel que dé **12 dB o más**. Ese nivel, menos la pérdida
   del cable, es la sensibilidad a 12 dB SINAD. Pásalo a µV con la fórmula de arriba.
5. Para el criterio de la ETSI, repite los pasos 3 y 4 con `--psof` buscando **20 dB**.
6. Repite en 433,500 MHz, y si quieres en los extremos de cada banda (144 / 146 y 430 / 440 MHz).

Guarda los `.txt` (`-o`): llevan las capturas enteras y se pueden volver a calcular después:
```
py tools\rt880_diag.py pa5 sinad_-120.txt --tono 1000 [--psof]
```

## Qué apuntar

| Frecuencia | Nivel (dBm) | SINAD | SINAD psof. | Notas |
|---|---|---|---|---|
| 145,500 | −60 | | | |
| 145,500 | … | | | |

Con la tabla, el resultado va a [COMPROBACIONES](COMPROBACIONES.md) y se compara con los 0,22 µV de fábrica. Con la
misma tabla se puede calibrar el S-meter: la lectura de RSSI de cada nivel, con `orden COM3 S`.

## Límites de esta medida

- El audio pasa por los filtros del BK4819 (graves cortados, desénfasis) antes de PA5, como pasaría hasta el altavoz.
  Es lo que oye quien usa la radio, pero no es la salida plana de un laboratorio.
- Las capturas duran 0,26 s; por eso se hacen 10 y se suman las potencias, como promedia un medidor de SINAD.
- El reloj del muestreo del diagnóstico puede ir desviado hasta un 3 %: el programa busca el tono alrededor de 1 kHz.
- Es una medida de un solo generador. Selectividad, bloqueo e intermodulación piden dos y quedan para después.
