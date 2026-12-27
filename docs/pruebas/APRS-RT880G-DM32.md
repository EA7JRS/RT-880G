# APRS con señal débil: RT-880G frente a DM-32

Medido el 2026-12-26 en el PC. Compara los **decodificadores** de las dos radios con el mismo audio y el mismo ruido: el de esta radio (`main`, 0.0.1) y el de la Baofeng DM-32UV con WAVE-X+ 2.1.29 (`afsk.c` y `fsk48.c`, iguales que las copias de `core/wavexplus`; no han cambiado en recepción desde la 2.1.24). Dire Wolf (`atest`, commit de `master` del 2026-12-26) va como referencia.

**No mide la sensibilidad de RF** (cuántos µV hacen falta en la antena): eso depende de cada receptor y solo se puede medir con las radios y un generador. Cómo hacerlo: [PLAN-RF.md](PLAN-RF.md) (PR 31). Lo de aquí es cuánto ruido aguanta cada uno con el audio ya demodulado. **Nada está probado en una radio.**

## Qué se compara

| | RT-880G | DM-32 (WAVE-X+) |
|---|---|---|
| AFSK 1200, si el audio llega al micro | `afsk12.c`: 12 000 muestras/s, siete decisores, reloj que sigue el paso | `afsk.c`: 8000 muestras/s, tres decisores |
| AFSK 1200, por el chip | un decisor, como entrega el CMX868 (es un modelo, **no** el chip) | — |
| FSK 4800 (perfil FSK de los trackers) | `g3ruh_muestras()` de `afsk12.c`, cinco muestras por bit | `fsk48.c`, un decisor |
| FSK 9600 | el mismo motor | no lo recibe: su módem y su audio de voz no llegan |
| 300 bd de onda corta | `afsk300.c` | no tiene HF |

Qué camino use la RT-880G a 1200 lo dirá la prueba de PA5 ([ficha 10](../drivers/10-audio-dsp.md)).

## AFSK 1200

TNC Test CD 2.0 de WA8LMF, con ruido blanco añadido (`debil.sh rx`). Tramas correctas; entre paréntesis, las que salen y ningún decodificador lee así en el audio sin ruido.

### Pista 1 · 40 minutos de tráfico real, audio plano

| Ruido | RT-880G, audio al micro | RT-880G, modelo del CMX868 | DM-32 | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1038 | 1013 | 985 | 1003 | 1032 |
| 3000 | 1033 | 987 | 971 | 988 | 1014 (1) |
| 6000 | 960 | 722 | 655 (1) | 755 | 935 |
| 9000 | 520 | 319 | 250 (1) | 349 | 490 |
| 12000 | 283 | 71 | 28 | 136 | 245 |

### Pista 2 · el mismo tráfico, con desénfasis

| Ruido | RT-880G, audio al micro | RT-880G, modelo del CMX868 | DM-32 | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 1030 | 954 | 945 | 983 | 1017 |
| 300 | 1018 | 907 | 926 | 949 | 1007 |
| 450 | 974 | 586 (1) | 831 | 768 | 952 |
| 600 | 719 | 256 | 472 | 364 | 643 |
| 900 | 244 | 24 (1) | 74 | 52 | 220 (1) |

### Pista 4 · móvil en ruta

| Ruido | RT-880G, audio al micro | RT-880G, modelo del CMX868 | DM-32 | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 111 | 102 | 102 | 103 | 111 |
| 6000 | 109 | 95 | 96 | 96 | 108 |
| 9000 | 101 | 28 | 19 | 36 | 94 |
| 12000 | 17 | 0 | 0 | 0 | 4 |

### Pista 3 · 100 ráfagas Mic-E

| Ruido | RT-880G, audio al micro | RT-880G, modelo del CMX868 | DM-32 | Dire Wolf | Dire Wolf -P A+ -F 1 |
|---|---|---|---|---|---|
| 0 | 100 | 100 | 100 | 100 | 100 |
| 8000 | 100 | 97 | 98 | 96 | 100 |
| 12000 | 96 | 23 | 8 | 30 | 89 |

## FSK 4800

Las 200 primeras tramas distintas de la pista 1, emitidas como las emiten la radio y los trackers (24 000 muestras/s, 16 384 de pico), con ruido blanco (`cmp4800.py`). Ninguna trama equivocada en ninguna casilla.

| Ruido | AX.25: RT-880G | AX.25: DM-32 | IL2P+CRC: RT-880G | IL2P+CRC: DM-32 |
|---|---|---|---|---|
| 0 | 200 | 200 | 200 | 200 |
| 6000 | 200 | 189 | 200 | 200 |
| 8000 | 193 | 83 | 200 | 200 |
| 10000 | 99 | 13 | 195 | 156 |
| 11000 | 47 | 4 | 173 | 80 |
| 12000 | 19 | 1 | 124 | 21 |

Dire Wolf no tiene FSK 4800.

## En decibelios

Cuánto ruido más aguanta la RT-880G hasta leer la mitad de las tramas que lee sin ruido (interpolando entre las filas):

| Caso | RT-880G, audio al micro | RT-880G, modelo del CMX868 |
|---|---|---|
| 1200, pista 1 (audio plano) | 1,9 dB mejor | 0,5 dB mejor |
| 1200, pista 2 (desénfasis) | 1,7 dB mejor | 1,6 dB peor |
| 4800, AX.25 | 2,3 dB mejor | — |
| 4800, IL2P+CRC | 1,3 dB mejor | — |

Con ruido fuerte la diferencia en tramas es mucho mayor: con la pista 1 y ruido 12 000, 283 frente a 28.

## Qué dice

1. **Si la placa da el audio al micro, la RT-880G recibe APRS mejor que la DM-32 en todos los casos**: entre 1,3 y 2,3 dB, y supera también a Dire Wolf en su mejor ajuste.
2. **Si solo queda el CMX868**, la ventaja depende del audio. Con audio plano queda medio decibelio por encima de la DM-32. Con desénfasis, 1,6 dB por debajo: un decisor solo no compensa el descuadre entre los dos tonos, y los tres de `afsk.c` sí. El modelo no es el chip: el CMX868 real puede salir algo mejor o peor.
3. **9600 y 300 bd solo los tiene la RT-880G.**
4. A 4800, el IL2P+CRC de los trackers ayuda a las dos. La DM-32 se queda en la mitad de las tramas con unos 10 700 de ruido; la RT-880G, con unos 12 500.

## Repetirlo

```sh
cd tools/tnc_bench
ATEST=/ruta/a/direwolf/build/src/atest ./debil.sh rx pista1.raw "0 3000 6000 9000 12000"
./cmp4800.py tramas.txt "0 6000 8000 10000 11000 12000"
```

`debil.sh` da las cinco columnas de 1200 (la de la DM-32 es `afsk.c a 8 kHz`). `tramas.txt`: TNC2, una por línea; aquí, `./afsk_bench rx pista1.wav lista | cut -f2 | awk 'length($0) < 120 && !v[$0]++' | head -200`. El audio del disco no va en el repositorio: tiene dueño.
