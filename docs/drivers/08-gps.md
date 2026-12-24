# 08 · GPS

| Dato | Valor | Confianza |
|---|---|---|
| Entrada | PA3, USART2 RX ← TXD del módulo (pin 2) | [B] |
| Habilitación | PB9 alto | [B] |
| Velocidad | 9600 8N1 por defecto | [A] |
| Módulo | ATGM336H-5N-3x (GPS + BeiDou) en una 880G desmontada | [C], falta verlo en la nuestra |

## ATGM336H-5N (manual 1.3, enero de 2018) [A]

| Parámetro | Valor |
|---|---|
| Chip | AT6558, 32 canales |
| Encapsulado | 10,1 × 9,7 × 2,4 mm, 18 pines |
| Sensibilidad | −148 dBm en frío, −162 dBm en seguimiento |
| Primera posición | ≤ 35 s en frío, ≤ 1 s en caliente |
| Precisión | 2,5 m (CEP50); velocidad 0,1 m/s |
| Refresco | 1 Hz por defecto, 10 Hz como máximo |
| Velocidad del puerto | 4800 a 115200 |
| Consumo | < 25 mA a 3,3 V |
| Límites | 18 000 m y 515 m/s |

La etiqueta del módulo dice qué sistemas recibe:

| Sufijo | Sistemas |
|---|---|
| 5N-11 | GPS |
| 5N-21 | BeiDou |
| 5N-31 | GPS + BeiDou |
| 5N-51 | GPS + GLONASS |
| 5N-71 | GPS + BeiDou + GLONASS |

### Qué mirar en la placa

- **Pin 3 (RXD)**: si llega al MCU, se podría configurar (refresco, sistemas, ahorro). No se conoce esa conexión.
- **Pin 5 (ON/OFF)**: apaga a nivel bajo, lo que encaja con PB9 alto = encendido. Es una deducción.
- **Pin 6 (VBAT)**: un tercero midió **0 V con la radio apagada** en una 880G ([desmontaje](../DESMONTAJES.md)): cada encendido es en frío, unos 35 s [C].
- **Pin 4 (1PPS)**: si llegara al MCU daría hora exacta.

El módulo avisa del estado de la antena: `$GPTXT,01,01,01,ANTENNA OPEN*25`, `SHORT*63` y `OK*35`. Sumas comprobadas. Con antena pasiva puede informar «OPEN» sin que haya avería: se muestra solo en diagnóstico.

## Conflicto

Fábrica cambia PA2 (respuesta del módem) al activar el GPS [B]: los dos drivers comparten ese pin y necesitan arbitraje.

nicFW avisa de que el módulo mete ruido en TX y RX [C] y permite callarlo. Se medirá antes de decidir.

## Requisitos

- Analizador según [`../normas/NMEA-0183.md`](../normas/NMEA-0183.md), sin memoria dinámica, con longitud acotada y suma obligatoria.
- La posición lleva **edad**. Sin fijación reciente no hay baliza de posición.
- Validación de rangos, saltos imposibles y fecha.
- Rumbo solo por encima de una velocidad mínima: **el GPS no es una brújula magnética**. Parado, la pantalla debe indicarlo.

## Qué mejoraremos

- Smart beaconing con los mismos parámetros que el tracker.
- Vista de satélites correcta con varios sistemas.
- GPS siempre encendido mientras haga falta: sin VBAT, apagarlo entre posiciones cuesta un arranque en frío.
- Geodesia y declinación WMM desde `aprs-core/geo`.
- Pruebas con los registros reales de gpsd.
