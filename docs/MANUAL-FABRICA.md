# Manual de usuario de fábrica

Datos sacados del manual del RT-880G de Radtel (71 páginas, traducción automática al español de junio de 2025, firmware V1.05; copia de Manuel, 2026-12-30, que no va en el repositorio). Todo es **[C]** salvo que otra fuente lo confirme: el texto traducido tiene errores visibles, y las cabeceras «recepción» y «transmisión» de la tabla técnica están cambiadas. El PDF no se sube: es de Radtel.

## Especificaciones

| Parámetro | Valor | Qué supone para nosotros |
|---|---|---|
| **TX** | 18–32, 136–174 y 400–520 MHz | **No incluye 50 ni 70 MHz.** Ahí no hay garantía de filtros ni de potencia |
| RX | 18–620 y 840–1000 MHz | el selector interno llega a más (ficha 03); más allá, sin garantía |
| FM comercial y onda corta | 64–108 MHz; 2,3–30 MHz (otra página dice 2,0–30); MW 520–1710 kHz; LW 153–279 kHz | la hoja del SI4732 acaba en 26,1 MHz |
| Modulación de emisión | **solo F3E (FM)**, en la especificación técnica | la AM y la banda lateral salen solo en recepción; en el manual no hay AM en emisión, tampoco en la CB |
| Marcado CE | la frase corta de RED 2014/53/UE, RoHS 2011/65/UE y RAEE 2012/19/UE; la declaración completa, «en www.radtel.com» | no dice con qué normas armonizadas: para la CB haría falta EN 300 433 |
| Potencia | ≤ 10 W | |
| Consumo | TX ≤ 2,5 A, RX ≤ 350 mA, espera ≤ 100 mA, a 7,4 V | presupuesto de batería |
| Ciclo de trabajo de TX | 50 % como máximo | límite para APRS, balizas y repetidor |
| Sensibilidad (12 dB SINAD) | 0,22 µV en ancho y 0,25 µV en estrecho (−120 y −119 dBm en 50 Ω) | **valor a igualar o mejorar** en la puerta P2 |
| Intermodulación | 65 dB ancho, 60 dB estrecho | |
| Desviación máxima | ±5 kHz ancho, ±2,5 kHz estrecho | la IARU pide ±3 kHz en bandas de radioaficionado |
| Estabilidad | ±2,5 ppm | coincide con la ficha 02 |
| Audio | ≤ 1 W en 16 Ω, distorsión < 5 % | |
| Memorias | 1024 canales, 256 zonas, 3 VFO | mínimo a mantener |
| GPS | 9600 baudios de serie | coincide con el ATGM336H |

**Dos antenas.** La 1 (principal) sirve para toda la TX y la RX normal. La 2 es solo para FM comercial y LW/MW/SW. La interfaz debe decir **qué antena hace falta** al cambiar de banda, también al elegir un rango de TX.

**Un solo receptor a la vez.** El propio manual dice que el modo de espera múltiple vigila A, B y C pero solo recibe una. Encaja con el esquema, que no da antena al segundo BK4819.

El manual describe un cambio de rango (18–64, 64–620 y 840–1000 MHz) que **reinicia la radio**. Mejora posible: cambiar de rango sin reiniciar, conmutando el relé en RX.

## Funciones que conservamos

Multi-PTT, VOX, CTCSS/DCS, 1750 Hz, DTMF, desplazamiento de repetidor, escaneo CO/TO/SE, espectro, frecuencímetro, FM y onda corta con BFO, APRS (baliza inteligente, por tiempo y tras PTT; Mic-E; lista de balizas), pista GPS, APO, bloqueo de teclado y límite de tiempo de TX.

## Funciones que no llevará

Decidido por Manuel el 24 de diciembre de 2026. No se programan, ni siquiera ocultas o desactivadas.

| Función de fábrica | Motivo |
|---|---|
| Codificador de voz (1–8) | el reglamento español no deja codificar para ocultar el significado (art. 30.2) |
| Escucha remota por DTMF | cualquiera con el código abre el micrófono y la radio emite 60 s |
| Aturdir / matar por DTMF | puede dejar la radio inservible desde el aire; «matar» no se recupera sin código |

Consecuencia: **ningún tono DTMF recibido ejecuta órdenes ni activa la TX**. El DTMF recibido solo se muestra.

## Funciones que proponemos cambiar

| Función de fábrica | Problema | Propuesta |
|---|---|---|
| Repetidor de banda cruzada | es una estación automática: exige condiciones propias (ver [BANDAS](normas/BANDAS.md)) | apagado de serie, con aviso, identificación y límite de tiempo |
| Digipeater APRS | igual que el anterior; además usa nombres libres y contraseña remota | apagado de serie, con las reglas comunes de `aprs-core` |
| Tono de fin y tono de cola | ocupan canal | apagados de serie |
| Ajuste temporal de potencia | el manual avisa de que puede dañar el PA | fuera del menú; potencia solo desde la calibración |
| Ajuste temporal de RX (umbrales sueltos) | descalibra el squelch | sustituirlo por un squelch de 0 a 10 sobre la calibración |
| TOT desactivable | una PTT atascada transmite sin fin | siempre activo, con máximo fijo |
| Posición en el tono de fin | formato propio, incompatible | solo APRS |

## Por confirmar en el equipo

1. Potencia y armónicos en 10 m, 2 m y 70 cm. En 6 m y 4 m ya hay [medidas de un tercero](DESMONTAJES.md): no son utilizables.
2. Hora: el manual dice que se pierde al apagar. Se tomaría del GPS.
3. Botones: la alarma y las dos teclas laterales admiten pulsación corta y larga.
