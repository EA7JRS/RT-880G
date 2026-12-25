# Línea base de recepción APRS

Medida el 2026-12-24 en PC con el **TNC Test CD 2.0 de WA8LMF** (Stephen H. Smith, reedición de 2025). El audio tiene copyright y **no se sube** al repositorio.

## Resultado

Tramas correctas por pista. La nuestra es `aprs-core` (commit `24a1ae2`) con un demodulador FSK de **una sola rama**, como el CMX868. Dire Wolf, commit `eda1383`.

| Pista | `aprs-core` + 1 rama | Dire Wolf A sin corrección | Dire Wolf A | Dire Wolf A+ |
|---|---|---|---|---|
| 1 · Tráfico real saturado, audio plano | **1013** | 1003 | 1018 | 1032 |
| 2 · Igual que el juego de prueba, con deénfasis | **954** (987 con preénfasis) | 983 | 1001 | 1017 |
| 3 · 100 ráfagas Mic-E idénticas | **100** | 100 | 100 | 100 |
| 4 · Móvil en ruta, señal variable | **102** | 103 | 107 | 111 |

- `aprs-core` y Dire Wolf corrigen 1 bit (y 2 contiguos en el nuestro). De las 16 tramas corregidas en la pista 1, al menos 14 las obtiene también Dire Wolf de forma independiente.
- El folleto del disco describe la pista 2 como la 3 con deénfasis; por el número y contenido de las tramas, lo que contiene es el tráfico de la pista 1.

## Qué nos dice

1. **La parte digital común está a la altura**: con una rama sencilla queda a un 2 % de Dire Wolf A+ en tráfico real.
2. **El audio plano importa.** Con deénfasis se pierde un 6 % (1013 → 954); compensándolo se recupera más de la mitad. En la radio hay que llevar al módem audio **sin deénfasis**, si la placa lo permite, y probar el ecualizador del CMX868.
3. El margen que queda es del demodulador: varias ramas en paralelo dan un 2 % más en la pista 1 y un 9 % más en la 4. Con el CMX868 no se puede; con audio en el MCU (ficha 10), sí.

**Esto no mide el CMX868 real** ni el receptor: es la referencia con la que se compararán.

## Tolerancia al ruido (pista 3, ruido blanco añadido en 24 kHz de banda)

| Ruido RMS | 0–6000 | 8000 | 10000 | 12000 | 15000 |
|---|---|---|---|---|---|
| Tramas de 100 | 100 | 95 | 72 | 28 | 1 |

Valores relativos: sirven para detectar regresiones, no son dBm.

## Con el código de la radio (2026-12-25)

`radio_bench` pasa las mismas pistas por lo que lleva la radio: las copias de WAVE-X+ de `core/wavexplus` y la emisora (`aprs_oida`: estaciones y mensajes). Dos caminos:

- **módem**: un decisor y un bit por símbolo, como entrega el CMX868.
- **micro**: el audio a 8 kHz por el nivelador (`core/src/nivel.c`) y `afsk.c`, el demodulador de enteros del DM-32, con tres decisores. Es el camino si el audio llega al procesador ([ficha 10](../drivers/10-audio-dsp.md)).

| Pista | Módem | Micro | Alguno de los dos |
|---|---|---|---|
| 1 | 1013 | 981 | 1018 |
| 2 | 954 (987 con preénfasis) | 940 (973) | 971 |
| 3 | 100 | 100 | 100 |
| 4 | 102 | 99 | 104 |

Los dos caminos leen casi las mismas tramas: tener los dos a la vez daría un 0,5 % más en la pista 1 y un 2 % en la 2.

### El nivel del audio

`afsk.c` trabaja con enteros y con audio flojo pierde tramas. La pista 1 está a −12 dBFS y la 2 a −22 dBFS (RMS).

| Audio multiplicado por | 4 | 1 | 0,25 | 0,06 | 0,015 |
|---|---|---|---|---|---|
| Pista 1, sin nivelador | | 986 | 981 | 978 | 610 |
| Pista 1, con nivelador | 995 | 981 | 982 | 982 | 985 |
| Pista 2, sin nivelador | | 937 | 558 | 2 | 0 |
| Pista 2, con nivelador | 939 | 940 | 939 | 941 | 937 |

El nivelador sigue el pico del audio: sube en el acto, para no recortar, y baja en un octavo de segundo. Con medio segundo, tras una trama fuerte se perdían las flojas (909 en la pista 2). Ocupa 88 bytes. El camino del módem, en coma flotante, no depende del nivel: 1013 y 954 con el audio hasta 64 veces más flojo.

### Ruido (pista 3, tramas de 100)

| Ruido RMS | 6000 | 8000 | 10000 | 12000 | 15000 |
|---|---|---|---|---|---|
| Módem | 100 | 95 | 74 | 28 | 1 |
| Micro | 100 | 96 | 69 | 6 | 0 |

### Lo que entiende de cada trama

`cruce.py` compara lo que saca la radio de cada trama con [aprslib](https://github.com/rossengeorgiev/aprs-python) y con `decode_aprs` de Dire Wolf. De las 4289 tramas leídas en las cuatro pistas, 955 son distintas:

- La radio da por APRS las 955, y las pistas enteras pasan con vigilancia de memoria sin un aviso.
- **Posición**: de las 806 que la llevan según la radio o Dire Wolf, coincide en 805.
- La que no coincide: `!3301.22n/11653.34w_wx`, con el hemisferio en minúsculas. La norma pide mayúsculas; Dire Wolf y aprslib la aceptan (Dire Wolf, con un aviso) y nosotros no damos posición.
- **GPS en crudo** (`$GPRMC`, `$GPGGA`; 143 tramas distintas): damos la posición, pero no la velocidad y el rumbo de RMC (130 tramas; en 40 el vehículo se movía) ni la altitud de GGA (13), que Dire Wolf sí da. La radio calcula después el rumbo y la velocidad con dos posiciones; la altitud, no.
- En lo que aprslib difiere y Dire Wolf no (28), acertamos nosotros: tramas de terceros, que aprslib no abre, y el viento de un parte meteorológico, que toma por velocidad.
- Damos la altitud `/A=` de los partes meteorológicos, que los otros dos no buscan.

Las dos diferencias (minúsculas y GPS en crudo) son del analizador común: se corrigen en [`aprs-core`](https://github.com/EA7JRS/aprs-core), no aquí. **Pendiente de decidir.**

En la pista 1 se oyen 124 estaciones y objetos distintos en 26 minutos, y en la lista caben 24: 356 veces entró una echando a la más antigua. Es el tráfico de Los Ángeles en 2005; no se ha cambiado nada.

## Repetirlo

```
ffmpeg -i "01_40-Mins-Traffic -on-144.39.flac" -ac 1 -ar 48000 -f s16le t1.raw
make -C tools/tnc_bench radio_bench
make -C tools/tnc_bench tnc_bench APRS_CORE=/ruta/a/aprs-core
tools/tnc_bench/tnc_bench t1.raw                        # el núcleo común: tramas
tools/tnc_bench/radio_bench t1.raw modem                # el código de la radio, un decisor
tools/tnc_bench/radio_bench t1.raw mcu                  # nivelador y afsk.c a 8 kHz (mcu0: sin nivelador)
tools/tnc_bench/radio_bench t2.raw mcu pre=0.95         # con preénfasis
tools/tnc_bench/radio_bench t3.raw mcu ruido=8000       # con ruido
tools/tnc_bench/radio_bench t1.raw mcu nivel=0.06       # con el audio más flojo
tools/tnc_bench/radio_bench t1.raw modem lista > t1.tsv # cada trama y lo que se entiende de ella
tools/tnc_bench/cruce.py t1.tsv /ruta/a/direwolf/build/src/decode_aprs   # necesita aprslib
make -C tools/tnc_bench radio_bench_san                 # lo mismo con vigilancia de memoria
```

## En la radio

1. Pista 3 modulando un generador de RF con unos 3 kHz de desviación. El autor propone 3,5; la IARU recomienda 3.
2. Bajar el nivel hasta perder tramas y anotar los dBm con 90 % y 50 % de éxito.
3. Primero con el **firmware de fábrica**, luego con el nuestro. Las pistas 5, 6 y 7 (tonos planos, +6,7 dB y −6,4 dB medidos) revelan el énfasis del camino de audio.
