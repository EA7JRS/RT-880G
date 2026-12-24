# 10 · Audio y DSP

> **Es la mayor incógnita del proyecto.** De ella dependen los filtros propios, el reductor de ruido, el decodificador CW, VOR, SAME y EPIRB 406.

## Lo que se sabe [B]

- El audio del BK4819 es **analógico**: chip → conmutador U501 → volumen (potenciómetro) → amplificador → altavoz. No pasa por el MCU.
- El BK4819 no documenta salida digital de audio.
- El SI4732 sí tiene salida digital, pero no consta que esté cableada al MCU.
- El ADC de fábrica solo lee batería y teclas.

## La vía posible: PA5 [H]

En el esquema V2, el pin de tono PA5 (DAC2 / ADC1_IN5) se une a la línea AUDIO por **47 kΩ y 100 nF**. Esa rama es bidireccional: con el DAC apagado, el audio recibido *podría* llegar a PA5.

Pendiente de comprobar:

- Que R565 y C583 estén montados en la 880G.
- Punto de reposo: el condensador bloquea la continua y no se conoce la polarización.
- Amplitud, ancho de banda y saturación.

**Capturar no es lo mismo que filtrar.** Aunque PA5 funcione como entrada, sería un solo pin para entrar y salir:

| Función | ¿Bastaría con PA5 como entrada? |
|---|---|
| Decodificar CW, SAME | sí, si el nivel es suficiente |
| Espectro de audio, *waterfall* | sí |
| VOR | probable, si pasa el tono de 30 Hz y la subportadora de 9960 Hz |
| EPIRB 406 | dudoso: hay que medir la banda y la fase |
| Filtro CW, notch y reductor **en el altavoz** | **no**, sin otra salida o una modificación de la placa |

## Prueba propuesta

1. Diagnóstico **solo RX**: 2048 muestras a 8 kHz de PA5, volcadas por el cable.
2. Tres condiciones: squelch cerrado, portadora sin modular y tonos de 300, 1000 y 2500 Hz.
3. Válido si el tono aparece limpio, sin recorte, y el teclado sigue respondiendo.

F2 ya tiene una herramienta equivalente (MIT), sin resultados publicados en su repositorio.

## Mientras tanto

La calidad de audio se trabaja en los chips: respuesta del BK4819 (`0x54`, `0x55`, `0x75`), compansor, ancho de banda, y filtros y *soft mute* del SI4732. La interfaz **no mostrará** filtros propios como disponibles hasta que lo estén.
