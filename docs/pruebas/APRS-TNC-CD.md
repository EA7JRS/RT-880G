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

## Repetirlo

```
ffmpeg -i "01_40-Mins-Traffic -on-144.39.flac" -ac 1 -ar 48000 -f s16le t1.raw
make -C tools/tnc_bench APRS_CORE=/ruta/a/aprs-core
tools/tnc_bench/tnc_bench t1.raw            # tramas
tools/tnc_bench/tnc_bench t2.raw 0.95       # con preénfasis
tools/tnc_bench/tnc_bench t3.raw 0 8000     # con ruido
```

## En la radio

1. Pista 3 modulando un generador de RF con unos 3 kHz de desviación. El autor propone 3,5; la IARU recomienda 3.
2. Bajar el nivel hasta perder tramas y anotar los dBm con 90 % y 50 % de éxito.
3. Primero con el **firmware de fábrica**, luego con el nuestro. Las pistas 5, 6 y 7 (tonos planos, +6,7 dB y −6,4 dB medidos) revelan el énfasis del camino de audio.
