# 08 · GPS

| Dato | Valor | Confianza |
|---|---|---|
| Entrada | PA3, USART2 RX | [B] |
| Habilitación | PB9 alto | [B] |
| Velocidad | 9600 8N1 por defecto; configurable en fábrica | [B] |
| Módulo | ATGM336H en fotos de una 880 | [C] |

- No hay línea de transmisión conocida hacia el GPS: **no se podría configurar**, solo escuchar. Se confirmará con fotos.
- Fábrica cambia PA2 (respuesta del módem) al activar el GPS [B]: los dos drivers comparten ese pin y necesitan arbitraje.
- Hay variantes del módulo con distintas constelaciones, así que se aceptan todos los prefijos: GP, GN, GL, GA, GB, BD.

## Requisitos

- Analizador NMEA sin memoria dinámica, con longitud acotada y suma de comprobación obligatoria.
- La posición lleva **edad**. Sin fijación reciente no hay baliza de posición.
- Validación de rangos, saltos imposibles y fecha.
- Hora del GPS como referencia de la radio.
- Rumbo solo por encima de una velocidad mínima: **el GPS no es una brújula magnética**. Parado, la pantalla debe indicarlo.

## Qué mejoraremos

- Smart beaconing con los mismos parámetros que el tracker.
- Apagado del GPS entre fijaciones para ahorrar batería.
- Geodesia y declinación WMM desde `aprs-core/geo`.
