# APRS de 1200 con señal débil

Medido el 2026-12-26 en el PC con el **TNC Test CD 2.0 de WA8LMF** y ruido blanco añadido. El audio del disco tiene dueño y **no se sube** al repositorio. Continúa la [línea base](APRS-TNC-CD.md).

El reto era **igualar o superar a Dire Wolf**, que es la referencia de los decodificadores de APRS, también con señal débil. El demodulador nuevo de la radio (`core/src/afsk12.c`) lo iguala o lo supera en todas las casillas: en las dos pistas largas saca más, limpias y con ruido.

**Nada de esto está probado en una radio.** Es el mismo código que llevará, con el audio de un disco. Falta saber si la placa puede dar al procesador el audio del discriminador ([ficha 10](../drivers/10-audio-dsp.md)); si no puede, el APRS de 1200 sigue por el CMX868, como hasta ahora.

## Recepción

Tramas correctas. Entre paréntesis, las que salen y ningún decodificador lee así en el audio sin ruido.

- **Radio: afsk12** — el demodulador nuevo, por `modem_audio()` como en la radio. Audio a 12 000 muestras por segundo.
- **Un decisor** — un solo decisor y un bit por símbolo, que es lo que entrega un chip como el CMX868. Es un modelo: **no es el CMX868**.
- **afsk.c a 8 kHz** — el demodulador de WAVE-X+ (DM-32), tres decisores.
- **Dire Wolf** — `atest` con sus ajustes de fábrica (perfil A, un decisor), y con lo mejor que tiene para 1200: `-P A+` (nueve decisores) y `-F 1` (arregla un bit). Commit `eda1383`.

### Pista 1 · 40 minutos de tráfico real, audio plano

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1039 | 1013 | 981 | 1003 | 1032 |
| 3000 | 1032 | 987 | 963 | 988 | 1014 (1) |
| 6000 | 959 | 722 | 637 (3) | 755 | 935 |
| 9000 | 524 | 319 | 225 (2) | 349 | 490 |
| 12000 | 286 | 71 | 28 | 136 | 245 |

### Pista 2 · el mismo tráfico, con desénfasis

El audio es mucho más flojo (2700 de valor eficaz frente a 8060): por eso el ruido es otro.

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1032 | 954 | 940 | 983 | 1017 |
| 300 | 1018 | 907 | 911 | 949 | 1007 |
| 450 | 976 | 586 (1) | 786 (1) | 768 | 952 |
| 600 | 727 | 256 | 412 (1) | 364 | 643 |
| 900 | 249 | 24 (1) | 53 | 52 | 220 (1) |

### Pista 4 · móvil en ruta, señal variable

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 111 | 102 | 99 | 103 | 111 |
| 3000 | 111 | 101 | 100 | 102 | 110 |
| 6000 | 108 | 95 | 96 | 96 | 108 |
| 9000 | 101 | 28 | 14 | 36 | 94 |
| 12000 | 19 | 0 | 0 | 0 | 4 |

### Pista 3 · 100 ráfagas Mic-E iguales

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 100 | 100 | 100 | 100 | 100 |
| 4000 | 100 | 100 | 100 | 100 | 100 |
| 8000 | 100 | 97 | 98 | 96 | 100 |
| 12000 | 96 | 23 | 6 | 30 | 89 |

### Qué dice

1. **Sin ruido, 1039 y 1032 tramas** en las pistas 1 y 2, frente a 1032 y 1017 de Dire Wolf en su mejor ajuste. La pista con desénfasis ya no se queda atrás: los siete decisores cubren el descuadre entre los dos tonos.
2. **Con ruido la ventaja crece.** A media altura (ruido 9000 en la pista 1), 524 frente a 490 de Dire Wolf y 319 de un decisor solo. Abajo del todo (12 000), 286 frente a 245 y 71: **cuatro veces** lo que saca un decisor solo.
3. **En el móvil**, que es para lo que más va a servir, 101 de 111 con ruido 9000, frente a 94 de Dire Wolf y 28 de un decisor.
4. Parte de lo que le faltaba a la cuenta anterior no era del demodulador: algunos repetidores emiten la misma trama dos veces seguidas (W6SCE-10 en el disco, a 0,3 s). Son dos tramas, y Dire Wolf las cuenta. Ahora solo se descarta la repetida que es la **misma** emisión leída por dos decisores.

## Cómo lo hace

1. **Más muestras.** A 8 kHz ni Dire Wolf llega (978 en la pista 1). A 12 000 hay diez muestras por bit.
2. **Paso-banda estrecho y largo**, de 1014 a 2386 Hz y 81 puntos. Con 61 se pierden 20 tramas a media altura; con 49, casi 40.
3. Cada tono se lleva a cero y se filtra con una **raíz de coseno alzado**. La amplitud de cada tono se compara con su propio pico y su valle.
4. **Siete decisores** a la vez, cada uno con su reloj de bit: uno con los tonos nivelados y seis con el tono de 2200 Hz pesado de 0,5 a 4 veces.
5. **Los bits dudosos.** Cada decisor guarda la trama en crudo y lo poco fiable que fue cada bit. Si el CRC no cuadra, prueba a cambiar los menos fiables: de uno en uno y de dos en dos entre los doce peores, y de tres en tres entre los ocho peores. De ahí sale una de cada cuatro tramas con ruido fuerte.
6. FX.25 e IL2P+CRC, con el código que ya había (`ax25.c`).

Todo en enteros: da lo mismo en el PC que en la radio.

## Tramas falsas: lo que hubo que cerrar

Arreglar bits tiene un precio. El CRC de AX.25 es de 16 bits: una prueba de cada 65 536 cuadra por casualidad. Con 48 pasadas de 25 minutos con ruido fuerte (27 000 tramas buenas) se vio de dónde salían las falsas, y se cerró una por una:

| De dónde salían | Falsas en 27 000 | Qué se hizo |
|---|---|---|
| Del arreglo de AX.25 de `ax25.c`, que prueba todos los bits de la trama y no solo los dudosos | 12 | Dentro de este demodulador no se usa |
| De cambiar tres bits | 4 | De tres en tres, solo entre los ocho peores. Queda 1 |
| De cambiar dos bits | 2 | De un trozo de audio sale una trama y no más, y una arreglada espera 1,3 s por si es un pedazo de otra que llega entera. Queda 1 |
| Limpia: un CRC que cuadra solo | 1 | Nada: le pasa a cualquier receptor de AX.25 |
| **Total** | **19** | **Quedan 3**: dos arregladas y la limpia |

Queda una arreglada en falso de cada 13 000 tramas, con ruido fuerte. A cambio de todo esto se pierde un 2 % de las tramas con ese ruido (27 100 en vez de 27 600).

Además, una trama arreglada solo vale si tiene pinta de APRS: indicativos de letras y cifras, UI, y texto ASCII sin caracteres de control. **Lo que se pierde:** una trama con letras de fuera del ASCII (una «ñ» en un comentario) solo entra si llega limpia.

**Para WAVE-X+.** El arreglo de `ax25.c` es el que usan el DM-32 y el camino del CMX868 de esta radio. En estas mismas pruebas deja pasar entre un 0,5 y un 1 % de tramas falsas con ruido fuerte (columna «afsk.c a 8 kHz»: 3 de 637, 2 de 225). Es una mejora que hay que hacer allí.

## Emisión: qué corrección de errores poner

Con señal débil lo que la radio puede hacer al emitir es elegir bien *APRS > FEC*. Las 200 primeras tramas distintas de la pista 1, emitidas en AFSK 1200 con cada una y con ruido (los tonos, 8200 de valor eficaz):

| Ruido | Lee | AX.25 | FX.25 16 | FX.25 32 | FX.25 64 | IL2P+CRC |
|---|---|---|---|---|---|---|
| 0 | la radio | 200 | 200 | 200 | 200 | 200 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 |
| 6000 | la radio | 200 | 200 | 200 | 200 | 199 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 (1) |
| 9000 | la radio | 200 | 200 | 200 | 200 | 199 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 |
| 12000 | la radio | 181 | 200 | 200 | 200 | 169 |
| | Dire Wolf | 164 | 198 | 199 | 200 | 174 (8) |
| 15000 | la radio | 34 | 87 | 158 | 199 | 16 |
| | Dire Wolf | 17 | 86 | 125 | 135 | 9 (33) |

1. **FX.25 con 64 bytes es lo que más aguanta**: con ruido 15 000 llegan 199 de 200, y en AX.25 a secas, 34. Con 32 bytes, 158.
2. **FX.25 lo lee también quien no lo conoce**: dentro va la trama AX.25 de siempre. Con IL2P no: quien no lo tenga no ve nada.
3. **IL2P+CRC no gana a FX.25 aquí** (169 frente a 200 con ruido 12 000) y cae antes que AX.25. Solo lo lee el primer decisor, y sin bits dudosos. Es lo siguiente por mejorar.
4. Dire Wolf da IL2P por bueno sin CRC: con ruido 15 000, de las 42 que saca, 33 **no son las que se emitieron**. La radio, ninguna: con IL2P exige el CRC, que es la regla de los trackers.
5. El precio es tiempo en el aire. De media, con un cuarto de segundo de banderas delante, cada una de estas tramas dura 0,66 s en AX.25; 1,0 s, 1,1 s y 1,3 s en FX.25 con 16, 32 y 64 bytes; y 0,8 s en IL2P+CRC.

De fábrica sigue AX.25 a secas, como el DM-32 y los trackers.

## Lo que cuesta

| | |
|---|---|
| Flash | 3,8 KB (la radio entera, 241 KB de 246) |
| RAM | 4,4 KB (la radio entera, 41 KB de 48) |
| Procesador | unas 1380 instrucciones por muestra: la mitad de un procesador a 48 MHz; a 150 MHz, la sexta parte. Contado, no medido en la radio |

Es el decodificador más caro de la radio. Lo que más pesa es el paso-banda de 81 puntos.

## Repetirlo

```sh
make -C core afsk12                 # la prueba del demodulador, con audio hecho a propósito
cd tools/tnc_bench
./debil.sh rx pista1.raw "0 3000 6000 9000 12000"
./debil.sh tx pista1.raw "0 6000 9000 12000 15000"
```

`pista1.raw`: la pista del disco a 48 000 muestras por segundo, mono, 16 bits. `ATEST` dice dónde está el `atest` de Dire Wolf; sin él salen solo las columnas de la radio.

## Pendiente

- Probarlo en la radio: si la placa da el audio, a qué nivel y con qué filtros.
- IL2P con los siete decisores y con bits dudosos.
- Lo mismo a 9600 (ahí Dire Wolf saca 66 de 100 y la radio, 54).
- Abaratar el paso-banda.
- El arreglo de AX.25 de `ax25.c`, en WAVE-X+.
