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

## Normas que usan el SINAD

Comprobado en los textos de la ETSI el 2027-01-01. La RT-880G es un equipo de radioaficionado y ninguna le obliga:
sirven de método y de vara de medir ([CONFORMIDAD](normas/CONFORMIDAD.md)).

| Norma | Equipos | Criterio | Límite de sensibilidad |
|---|---|---|---|
| [EN 300 086](https://www.etsi.org/deliver/etsi_en/300001_300099/300086/02.01.02_60/en_300086v020102p.pdf) V2.1.2, §8.1 | móvil terrestre de voz analógica, con conector de antena | 20 dB, psofométrico (UIT-T O.41), con al menos el 50 % de la potencia de audio nominal | **+6 dBµV de f.e.m.**; +12 en condiciones extremas |
| [EN 301 178](https://www.etsi.org/deliver/etsi_en/301100_301199/301178/02.02.02_60/en_301178v020202p.pdf) V2.2.2, §9.3 | portátil de VHF marino, no SMSSM | el mismo | los mismos, en 25 y en 12,5 kHz |
| EN 300 296 | móvil terrestre con antena integrada (PMR446 analógico) | 20 dB, en medida radiada (intensidad de campo) | sin leer |
| EN 300 225 | portátil de VHF marino de supervivencia (SMSSM) | 20 dB | sin leer |
| EN 301 166 | banda estrecha, parte analógica | 20 dB | sin leer |
| [EN 300 220-2](https://www.etsi.org/deliver/etsi_en/300200_300299/30022002/03.03.01_60/en_30022002v030301p.pdf) V3.3.1, §4.2.1 | corto alcance (SRD), 25 a 1000 MHz | receptor analógico: **20 dB**; digital: tasa de error de 10⁻³ | sin leer |

- **+6 dBµV de f.e.m. son −107 dBm**, 1 µV en bornes de 50 Ω: la f.e.m. es el doble de la tensión que llega a la
  radio. Es el número que hay que batir con `--psof` a 20 dB.
- **Modulación de prueba** (EN 300 086, §6.1): 1 kHz al 60 % de la desviación máxima, ±3 kHz en 25 kHz y ±1,5 kHz
  en 12,5 kHz. Es la de la tabla de abajo.
- **Canal adyacente** (§8.4): 60 dB en 12,5 kHz y 70 dB en 25 kHz, con la señal deseada a +6 dBµV y la otra
  subiendo hasta que el SINAD cae a 14 dB. Pide dos generadores.
- Los **12 dB sin ponderar** son el criterio de los fabricantes de radioaficionado (y de la TIA en América), no de
  estas normas. Se apuntan los dos.
- **Cómo se mide:** [ETR 027](https://www.etsi.org/deliver/etsi_etr/001_099/027/01_60/etr_027e01p.pdf) (1991, §2.2.3:
  el filtro de rechazo de banda del medidor de SINAD), continuado en el TR 100 027. **Incertidumbre:** ETR 028 y
  TR 100 028.
- **Nuestro medidor frente al ETR 027** (§2.2.3: el tono, 40 dB abajo al menos; plano hasta 0,6 dB fuera de él; y
  sin tono, no quitar más de 1 dB del ruido). `rt880_diag.py` no filtra: ajusta un seno y lo resta. Quita el tono
  **59 dB o más**, también con el reloj desviado un 3 %, y del ruido solo quita **0,01 dB**. Cumple con margen, y
  su prueba propia lo comprueba en cada cambio. El medidor de la pantalla DIAG (el de WAVE-X+) quita la componente
  exacta de 1 kHz de cada segundo: lo del ruido lo cumple igual; lo de los 40 dB depende de que el tono del
  generador sea de 1000 Hz justos, y está por medir con un generador.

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
