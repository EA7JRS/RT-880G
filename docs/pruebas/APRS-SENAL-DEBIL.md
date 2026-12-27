# APRS con señal débil: 1200, 4800, 9600 y 300 bd

Medido el 2026-12-26 en el PC con el **TNC Test CD 2.0 de WA8LMF** y ruido blanco añadido. El audio del disco tiene dueño y **no se sube** al repositorio. Continúa la [línea base](APRS-TNC-CD.md).

El reto era **igualar o superar a Dire Wolf**, que es la referencia de los decodificadores de APRS, también con señal débil. El demodulador nuevo de la radio (`core/src/afsk12.c`) lo iguala o lo supera en todas las casillas de 1200: en las dos pistas largas saca más, limpias y con ruido. El mismo motor lee ahora el **FSK de 4800 y 9600** (G3RUH) y el **IL2P**, y también ahí saca más que Dire Wolf en su mejor ajuste ([más abajo](#fsk-de-9600-y-4800)).

Comparado con la DM-32 (WAVE-X+): [APRS-RT880G-DM32.md](APRS-RT880G-DM32.md).

**Nada de esto está probado en una radio.** Es el mismo código que llevará, con el audio de un disco. Falta saber si la placa puede dar al procesador el audio del discriminador ([ficha 10](../drivers/10-audio-dsp.md)); si no puede, el APRS de 1200 sigue por el CMX868, como hasta ahora.

## Recepción

Tramas correctas. Entre paréntesis, las que salen y ningún decodificador lee así en el audio sin ruido.

- **Radio: afsk12** — el demodulador nuevo, por `modem_audio()` como en la radio. Audio a 12 000 muestras por segundo.
- **Un decisor** — un solo decisor y un bit por símbolo, que es lo que entrega un chip como el CMX868. Es un modelo: **no es el CMX868**.
- **afsk.c a 8 kHz** — el demodulador de WAVE-X+ (DM-32), tres decisores, como estaba en su 2.1.22. Con el arreglo de bits de la 2.1.24, que ya está en las copias de esta radio, la pista 1 da 985, 971, 655 (1), 250 (1) y 28.
- **Dire Wolf** — `atest` con sus ajustes de fábrica (perfil A, un decisor), y con lo mejor que tiene para 1200: `-P A+` (nueve decisores) y `-F 1` (arregla un bit). Commit `eda1383`.

### Pista 1 · 40 minutos de tráfico real, audio plano

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1038 | 1013 | 981 | 1003 | 1032 |
| 3000 | 1033 | 987 | 963 | 988 | 1014 (1) |
| 6000 | 960 | 722 | 637 (3) | 755 | 935 |
| 9000 | 520 | 319 | 225 (2) | 349 | 490 |
| 12000 | 283 | 71 | 28 | 136 | 245 |

### Pista 2 · el mismo tráfico, con desénfasis

El audio es mucho más flojo (2700 de valor eficaz frente a 8060): por eso el ruido es otro.

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1030 | 954 | 940 | 983 | 1017 |
| 300 | 1018 | 907 | 911 | 949 | 1007 |
| 450 | 974 | 586 (1) | 786 (1) | 768 | 952 |
| 600 | 719 | 256 | 412 (1) | 364 | 643 |
| 900 | 244 | 24 (1) | 53 | 52 | 220 (1) |

### Pista 4 · móvil en ruta, señal variable

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 111 | 102 | 99 | 103 | 111 |
| 3000 | 111 | 101 | 100 | 102 | 110 |
| 6000 | 109 | 95 | 96 | 96 | 108 |
| 9000 | 101 | 28 | 14 | 36 | 94 |
| 12000 | 17 | 0 | 0 | 0 | 4 |

### Pista 3 · 100 ráfagas Mic-E iguales

| Ruido | Radio: afsk12 | Un decisor (como el CMX868) | afsk.c a 8 kHz | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 100 | 100 | 100 | 100 | 100 |
| 4000 | 100 | 100 | 100 | 100 | 100 |
| 8000 | 100 | 97 | 98 | 96 | 100 |
| 12000 | 96 | 23 | 6 | 30 | 89 |

### Qué dice

1. **Sin ruido, 1038 y 1030 tramas** en las pistas 1 y 2, frente a 1032 y 1017 de Dire Wolf en su mejor ajuste. La pista con desénfasis ya no se queda atrás: los siete decisores cubren el descuadre entre los dos tonos.
2. **Con ruido la ventaja crece.** A media altura (ruido 9000 en la pista 1), 520 frente a 490 de Dire Wolf y 319 de un decisor solo. Abajo del todo (12 000), 283 frente a 245 y 71: **cuatro veces** lo que saca un decisor solo.
3. **En el móvil**, que es para lo que más va a servir, 101 de 111 con ruido 9000, frente a 94 de Dire Wolf y 28 de un decisor.
4. Parte de lo que le faltaba a la cuenta anterior no era del demodulador: algunos repetidores emiten la misma trama dos veces seguidas (W6SCE-10 en el disco, a 0,3 s). Son dos tramas, y Dire Wolf las cuenta. Ahora solo se descarta la repetida que es la **misma** emisión leída por dos decisores.

## Cómo lo hace

1. **Más muestras.** A 8 kHz ni Dire Wolf llega (978 en la pista 1). A 12 000 hay diez muestras por bit.
2. **Paso-banda estrecho y largo**, de 1014 a 2386 Hz y 81 puntos. Con 61 se pierden 20 tramas a media altura; con 49, casi 40.
3. Cada tono se lleva a cero y se filtra con una **raíz de coseno alzado**. La amplitud de cada tono se compara con su propio pico y su valle.
4. **Siete decisores** a la vez, cada uno con su reloj de bit: uno con los tonos nivelados y seis con el tono de 2200 Hz pesado de 0,5 a 4 veces.
5. **Los bits dudosos.** Cada decisor guarda la trama en crudo y lo poco fiable que fue cada bit. Si el CRC no cuadra, prueba a cambiar los menos fiables: de uno en uno y de dos en dos entre los doce peores, y de tres en tres entre los ocho peores. De ahí sale una de cada cuatro tramas con ruido fuerte.
6. **El reloj de bit sigue el paso del emisor**, no solo su fase: aguanta un reloj de audio hasta un 2,5 % rápido o lento, que es lo que puede desviarse el oscilador interno de esta radio. Cuesta medio punto de tramas con ruido.
7. **IL2P en los siete decisores.** Cada uno busca la sincronía, lee la cabecera y guarda el cuerpo con lo fiable que fue cada bit. Si no cuadra, se prueban los bits dudosos (hasta tres), y solo vale si después cuadra el CRC.
8. FX.25, con el código que ya había (`ax25.c`), que solo trabaja mientras entra algo.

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

Con el código de ahora (reloj que sigue el paso, IL2P) y otras 24 pasadas con ruido medio (pista 1 con ruido 6000 y pista 2 con 550): **21 677 tramas buenas y 3 equivocadas**, las tres arregladas. Una de cada 7000.

Además, una trama arreglada solo vale si tiene pinta de APRS: indicativos de letras y cifras, UI, y texto ASCII sin caracteres de control. **Lo que se pierde:** una trama con letras de fuera del ASCII (una «ñ» en un comentario) solo entra si llega limpia.

**Para WAVE-X+.** El arreglo de `ax25.c` es el que usan el DM-32 y el camino del CMX868 de esta radio. En estas mismas pruebas deja pasar entre un 0,5 y un 1 % de tramas falsas con ruido fuerte (columna «afsk.c a 8 kHz»: 3 de 637, 2 de 225). La corrección está hecha allí (WAVE-X+ 2.1.24, PR 183) y copiada aquí: el arreglo solo prueba los bits de los que el demodulador dudó. En esas 24 pasadas, a 8 kHz: de 14 141 buenas y 24 equivocadas a 15 166 y 1. El camino del CMX868 entrega los bits sin calidad, así que sigue probándolos todos, como antes; el de 300 bd sí da la calidad.

## Emisión: qué corrección de errores poner

Con señal débil lo que la radio puede hacer al emitir es elegir bien *APRS > FEC*. Las 200 primeras tramas distintas de la pista 1, emitidas en AFSK 1200 con cada una y con ruido (los tonos, 8200 de valor eficaz):

| Ruido | Lee | AX.25 | FX.25 16 | FX.25 32 | FX.25 64 | IL2P+CRC |
|---|---|---|---|---|---|---|
| 0 | la radio | 200 | 200 | 200 | 200 | 200 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 |
| 6000 | la radio | 200 | 200 | 200 | 200 | 200 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 (1) |
| 9000 | la radio | 200 | 200 | 200 | 200 | 200 |
| | Dire Wolf | 200 | 200 | 200 | 200 | 200 |
| 12000 | la radio | 180 | 200 | 200 | 200 | 200 |
| | Dire Wolf | 164 | 198 | 199 | 200 | 198 (1) |
| 15000 | la radio | 35 | 88 | 158 | 198 | 166 |
| | Dire Wolf | 18 | 85 | 123 | 136 | 88 (1) |
| 17000 | la radio | 1 | 7 | 53 | 122 | 44 |
| | Dire Wolf | 2 | 7 | 25 | 36 | 9 |

1. **A 1200, FX.25 con 64 bytes es lo que más aguanta**: con ruido 15 000 llegan 198 de 200, y en AX.25 a secas, 35. Con ruido 17 000, 122.
2. **FX.25 lo lee también quien no lo conoce**: dentro va la trama AX.25 de siempre. Con IL2P no: quien no lo tenga no ve nada.
3. **IL2P+CRC queda entre FX.25 con 32 y con 64 bytes** (166 con ruido 15 000, frente a 158 y 198), con menos tiempo en el aire que los dos. Se emite con su corrección al máximo: el nivel 1 de IL2P («max FEC»), 16 bytes de control por bloque, que es lo que Dire Wolf usa de fábrica. Con el nivel 0 (de 2 a 8 bytes según el tamaño), que es como se emitía antes, eran 79; y antes de leerlo con los siete decisores y los bits dudosos, 16.
4. **Lo lee quien no se haya actualizado**: la cabecera dice el nivel, y los trackers, el iGate, la app, el DM-32 y Dire Wolf leían ya los dos. Es un cambio de todo el ecosistema (`aprs-core`): los demás equipos emiten igual.
5. Con el nivel 0, Dire Wolf daba por buenas muchas tramas IL2P que no eran las emitidas (con ruido 15 000, 32 de las 42 que sacaba); con el nivel 1, una. La radio, ninguna: con IL2P exige el CRC, que es la regla de los trackers.
6. El precio es tiempo en el aire. De media, con un cuarto de segundo de banderas delante, cada una de estas tramas dura 0,66 s en AX.25; 1,0 s, 1,1 s y 1,3 s en FX.25 con 16, 32 y 64 bytes; y 0,89 s en IL2P+CRC (0,8 s con el nivel 0).

De fábrica sigue AX.25 a secas, como el DM-32 y los trackers.

## FSK de 9600 y 4800

El FSK de los trackers APRS LoRa+ y de cualquier G3RUH. Lo leía el decodificador de WAVE-X+ (`fsk48.c`, un decisor). Ahora lo lee el mismo motor de señal débil (`g3ruh_muestras()` en `afsk12.c`), a cinco muestras por bit: un paso-bajo de raíz de coseno alzado, un reloj que sigue el paso del emisor y tres decisores que cortan a tres alturas, con la misma cola de bits dudosos. En FSK cada bit del aire toca tres de la trama (el aleatorizador), y eso lo tiene en cuenta al probar.

Las mismas 200 tramas, emitidas por la radio a 9600 y con ruido (48 000 muestras por segundo; la señal, 16 384 de pico):

| Ruido | Radio: ahora | Radio: antes (`fsk48.c`) | Dire Wolf | Dire Wolf -P + -F 1 |
|---|---|---|---|---|
| 0 | 200 | 200 | 200 | 200 |
| 4000 | 200 | 200 | 200 | 200 |
| 6000 | 200 | 190 | 195 | 200 |
| 8000 | 192 | 77 | 107 | 190 |
| 9000 | 172 | 34 | 32 | 118 |
| 10000 | 85 | 6 | 6 | 43 |
| 11000 | 34 | 1 | 0 | 8 |
| 12000 | 9 | 0 | 0 | 1 |

Ninguna trama equivocada en ninguna casilla de la radio.

Con cada corrección de errores al emitir, a 9600 (la radio / Dire Wolf con `-P + -F 1`; entre paréntesis, las que no son las emitidas):

| Ruido | AX.25 | FX.25 16 | FX.25 32 | FX.25 64 | IL2P+CRC |
|---|---|---|---|---|---|
| 9000 | 161 / 113 | 189 / 159 | 198 / 195 | 200 / 200 | 198 / 198 (1) |
| 10000 | 95 / 44 | 124 / 59 | 170 / 114 | 196 / 179 | 193 / 174 |
| 11000 | 31 / 11 | 39 / 7 | 83 / 25 | 152 / 78 | 174 / 101 |
| 12000 | 15 / 1 | 7 / 0 | 26 / 2 | 60 / 7 | 113 / 36 |
| 13000 | 2 / 0 | 1 / 0 | 4 / 0 | 10 / 0 | 43 / 5 |
| Tiempo por trama | 0,16 s | 0,21 s | 0,22 s | 0,25 s | 0,19 s |

**A 9600, IL2P+CRC es lo que más aguanta**, y con menos tiempo en el aire que FX.25: con ruido 12 000 llegan 113 de 200, y con FX.25 de 64 bytes, 60. Con el nivel 0 de IL2P eran 21. A 4800 pasa lo mismo: 126 de 200 con ruido 12 000, donde con el nivel 0 llegaban 15.

Con audio de Dire Wolf (`gen_packets -B 9600 -n 100`, cien tramas con ruido creciente):

| Formato | Radio: ahora | Radio: antes | Dire Wolf | Dire Wolf -P + -F 1 |
|---|---|---|---|---|
| AX.25 | 74 | 54 | 66 | 69 |
| FX.25, 16 bytes | 69 | 63 | 67 | 71 |
| FX.25, 32 bytes | 74 | 67 | 70 | 71 |
| FX.25, 64 bytes | 78 | 70 | 74 | 75 |
| IL2P (el de Dire Wolf, sin CRC) | 64 | 58 | 77 | 78 |

A 4800 (24 000 muestras por segundo), que Dire Wolf no tiene en FSK:

| Ruido | Radio: ahora | Radio: antes (`fsk48.c`) |
|---|---|---|
| 0 | 200 | 200 |
| 6000 | 200 | 191 |
| 8000 | 198 | 99 |
| 10000 | 111 | 8 |
| 11000 | 40 | 1 |
| 12000 | 10 | 0 |

1. **A 9600 la radio pasa a Dire Wolf**: en su serie de cien tramas, 74 frente a 66 (69 con su mejor ajuste); antes eran 54. Con ruido 9000, 172 frente a 118.
2. **Con FX.25 de 16 bytes en la serie de Dire Wolf se queda dos por debajo de su mejor ajuste** (69 frente a 71). FX.25 lo corrige `ax25.c` con los bits de un solo decisor y sin saber cuáles son dudosos: ahí queda margen.
3. **IL2P sin CRC**: el de Dire Wolf no lo lleva, y la radio no da por buena una trama corregida sin él. Por eso 64 frente a 77. Con IL2P+CRC, que es lo que emiten la radio y los trackers, es al revés.
4. El reloj aguanta ±1,5 % (5 muestras por bit dan menos margen que las 10 de 1200).

## 300 bd de onda corta

WAVE-X+ retiró su receptor de 300 bd en la 2.1.22. Aquí sigue (`core/src/afsk300.c`), y al probarlo con ruido también antes y después de la trama, que es lo que hay siempre en onda corta, se vio que perdía casi todo. Tres cambios: el corte entre los dos tonos, a media altura entre el pico y el valle; el reloj de bit, que corrige menos de cada vez; y el arreglo de bits, solo en los dudosos. De 40 tramas hechas a propósito:

| Ruido (valor eficaz, en veces la amplitud del tono) | 0,2 | 0,3 | 0,4 | 0,5 | 0,6 | 0,7 | 0,8 |
|---|---|---|---|---|---|---|---|
| Señal sobre ruido en los 4 kHz del audio | 11 dB | 7 dB | 5 dB | 3 dB | 1 dB | 0 dB | -1 dB |
| Ahora | 40 | 40 | 39 | 39 | 31 | 14 | 1 |
| Antes (el de WAVE-X+) | 6 | 0 | 0 | 0 | 0 | 0 | 0 |

Aguanta la emisora 40 Hz fuera de frecuencia y el reloj de audio un 1 % rápido o lento. **No hay grabaciones reales de 300 bd con las que medirlo**: es audio hecho a propósito, sin desvanecimiento ni trayectos múltiples.

## Lo que cuesta

| | |
|---|---|
| Flash | 5,5 KB el motor entero, que sirve para 1200, 4800 y 9600; 1,0 KB el de 300 bd (la radio entera, 239,4 KB de 246) |
| RAM | 5,5 KB el motor, con la memoria de FX.25 e IL2P; 0,9 KB el de 300 bd (la radio entera, 33,3 KB de 48) |
| Procesador a 48 MHz, a 1200 | 40 % de media, 42 % en el peor bloque de 10 ms |
| Procesador a 48 MHz, a 9600 | 45 % de media, 59 % en el peor bloque |
| Procesador a 48 MHz, a 300 bd | 4 % |

Contado en instrucciones, a 1,5 ciclos por instrucción; **no medido en la radio**. A 150 MHz, la tercera parte. A 4800 entra la mitad de muestras que a 9600. Antes de esta vuelta el de 1200 costaba 52 % y 57 %: el código de FX.25 buscaba su marca en cada bit, y ahora solo trabaja mientras entra algo.

Los de 1200 y 9600 son los decodificadores más caros de la radio. A 1200 lo que más pesa es el paso-banda de 81 puntos.

La radio ya no lleva `afsk.c` ni `fsk48.c` de WAVE-X+: recibe con estos dos y arma ella la línea de FSK para emitir. Con eso quedan 6,6 KB de flash libres (eran 3,5) y 14,7 KB de RAM (eran 7,4).

## Repetirlo

```sh
make -C core afsk12                 # la prueba del demodulador, con audio hecho a propósito
cd tools/tnc_bench
./debil.sh rx pista1.raw "0 3000 6000 9000 12000"
./debil.sh tx pista1.raw "0 6000 9000 12000 15000"
./fsk_bench txl 9600 tramas.txt f.raw 3      # 200 tramas en FSK 9600 con FX.25 de 64 bytes
./afsk_bench ruido f.raw fr.wav 10000 1      # con ruido
./fsk_bench rx fr.raw                        # lo que lee la radio (fr.raw: fr.wav sin su cabecera)
```

`pista1.raw`: la pista del disco a 48 000 muestras por segundo, mono, 16 bits. `ATEST` dice dónde está el `atest` de Dire Wolf; sin él salen solo las columnas de la radio.

## Pendiente

- Probarlo en la radio: si la placa da el audio, a qué nivel y con qué filtros. A 9600 hace falta plano hasta unos 5 kHz.
- FX.25 con los bits de todos los decisores y con los dudosos como borrados.
- Abaratar el paso-banda de 1200 y el paso-bajo de 9600.
- 300 bd: grabaciones reales de onda corta, y más de un decisor.
