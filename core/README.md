# core/ · núcleo de señal

Filtros, demoduladores y decodificadores en C, **solo con enteros** y sin nada de la placa. Se prueban en el PC.

> **Nada de esto suena todavía en la radio.** Depende de que el audio llegue al MCU por PA5, que lo dirá el [diagnóstico](../docs/DIAGNOSTICO.md). Los filtros en el altavoz necesitan además una salida ([ficha 10](../docs/drivers/10-audio-dsp.md)).

```
make -C core test     # copias intactas, pruebas originales y tolerancia de reloj
make -C core medir    # flash, RAM y carga (arm-none-eabi-gcc y unicorn)
```

| Carpeta | Contenido |
|---|---|
| `wavexplus/` | Copias **sin cambios** de [WAVE-X+](https://github.com/EA7JRS/wavexplus). Commit y sumas en `ORIGEN.txt` |
| `port/` | Lo mínimo que esas copias piden a la placa: hora, contador, memoria de trabajo y `string.h` |
| `src/` | Lo propio de esta radio: el corrector de reloj, el VOR, el motor de APRS de señal débil (`afsk12`: AFSK 1200 y FSK 4800 y 9600) y el APRS de 300 bd de onda corta (`afsk300`) |
| `test/` | Pruebas propias |

Las copias **no se editan aquí**: el cambio va a WAVE-X+ y se repite `core/sincronizar.sh`. La CI falla si alguien toca una.

## Qué se ha traído y cuánto cuesta

Compilado con `-O2` para Cortex-M4. Se cuentan instrucciones con ruido fuerte de entrada; el porcentaje supone 1,5 ciclos por instrucción y **48 MHz**, la velocidad de fábrica. El chip llega a 150 MHz: a esa velocidad sería la tercera parte. Falta confirmarlo en la radio.

| Módulo | Flash | RAM | CPU a 48 MHz | Peor 10 ms |
|---|---|---|---|---|
| Filtro CW + ZIN | 3,9 KB | 4,7 KB | 1,9 % | 1,9 % |
| SSB 300-2700 + AGC + blanker | 3,9 KB | 4,7 KB | 3,3 % | 3,3 % |
| Notch adaptativo | 3,9 KB | 4,7 KB | 26,0 % | 26,0 % |
| Notch + reductor espectral | 3,9 KB | 4,7 KB | 46,2 % | 58,0 % |
| APRS 1200 de WAVE-X+ (`afsk.c`, a 8 kHz, con FX.25 e IL2P; la radio no lo lleva) | 9,2 KB | 2,8 KB | 23,1 % | 24,2 % |
| APRS 1200 de señal débil (`afsk12`, a 12 000 muestras/s) | 5,5 KB | 5,5 KB | 40,2 % | 41,9 % |
| FSK 9600 de señal débil (`afsk12`, a 48 000 muestras/s; a 4800, la mitad de muestras) | el mismo | la misma | 44,6 % | 59,4 % |
| APRS 300 bd de onda corta (`afsk300`) | 1,0 KB | 0,9 KB | 4,0 % | 4,0 % |
| FSK 4800 de WAVE-X+ (`fsk48.c`, solo RX; la radio no lo lleva) | 7,9 KB | 1,5 KB | 16,2 % | 17,2 % |
| DTMF, MDC, CW y 121,5 | 6,8 KB | 0,7 KB | 13,0 % | 13,2 % |
| CTCSS y DCS | 3,2 KB | 0,5 KB | 2,5 % | 2,6 % |
| SAME | 3,3 KB | 1,8 KB | 2,7 % | 2,8 % |
| DSC / LSD | 4,8 KB | 1,0 KB | 8,0 % | 8,6 % |
| Radiobaliza 406 | 6,1 KB | 2,9 KB | 5,1 % | 6,0 % |
| POCSAG | 2,5 KB | 4,9 KB | 7,0 % | 7,0 % |
| FLEX 1600 | 3,2 KB | 4,3 KB | 1,8 % | 1,9 % |
| SSTV | 5,3 KB | 2,1 KB | 17,2 % | 17,3 % |
| SSDV (FSK 4800, con dibujo) | 6,7 KB | 4,0 KB | 36,2 % | 36,6 % |
| VOR, a 24 000 muestras/s | 3,6 KB | 0,6 KB | 18,9 % | 19,4 % |
| Satélites: pasos y Doppler | 18,2 KB | 4,2 KB | 230 000 instrucciones por cálculo, unos 7 ms | — |
| RDS (grupos) | 3,2 KB | 0,4 KB | — | — |
| Manipulador CW | 0,7 KB | 0,0 KB | — | — |
| Corrector de reloj | 0,4 KB | 0,0 KB | 1,7 % | 1,7 % |

De los 4,7 KB de los filtros, 4 son del reductor espectral. La memoria no se suma: solo funciona a la vez lo que pida el modo elegido. SSTV, SSDV y 406 MHz comparten 2 KB, y no pueden coincidir.

**El APRS de señal débil es el decodificador más caro**, entre el 40 y el 60 % del procesador a 48 MHz. A 1200: un paso-banda de 81 puntos, cuatro paso-bajos de 25 y siete decisores, por cada muestra. A 9600: un paso-bajo de 15 puntos y tres decisores, a 48 000 muestras por segundo. Sus 5,5 KB de flash y 5,5 KB de RAM son los suyos, para los tres módems (dentro va la memoria de FX.25 e IL2P); usa además `ax25.c`, `fx25.c` e `il2p.c`, que ya están. Qué gana a cambio: [docs/pruebas/APRS-SENAL-DEBIL.md](../docs/pruebas/APRS-SENAL-DEBIL.md).

**El notch y el reductor son lo siguiente.** Buena parte se va en calcular el resto de una división por cada coeficiente. Es una mejora clara para hacer en WAVE-X+, y la aprovecharían las dos radios.

## El reloj de la RT-880G

La DM-32 recibe el audio ya muestreado por su chip de radio; aquí muestrea el MCU, con un oscilador interno de ±1 a ±2,5 %. Error que aguanta cada decodificador, con algo de ruido:

| Decodificador | Sin corregir | Con `reloj_audio` |
|---|---|---|
| APRS 1200 (`afsk.c`, a 8 kHz) | -1,50 a +2,50 % | -3,00 a +3,00 % |
| APRS 1200 de señal débil (`afsk12`) | -2,50 a +2,50 % | no la usa |
| FSK 4800 y 9600 de señal débil (`afsk12`) | -1,50 a +1,50 % | no la usa |
| APRS 300 bd (`afsk300`) | -1,00 a +1,00 % | sin probar |
| SAME | -3,25 a +3,00 % | -3,00 a +3,00 % |
| DSC / LSD | -1,00 a +0,25 % | -3,00 a +3,00 % |
| POCSAG 1200 | -0,25 a +0,50 % | -3,00 a +3,00 % |
| Radiobaliza 406 | -2,00 a +2,00 % | -3,00 a +3,00 % |
| FSK 4800 (`fsk48.c`) | -1,00 a +1,00 % | -3,00 a +3,00 % |
| Tono CTCSS | -0,50 a +0,50 % | -3,00 a +3,00 % |
| CW 20 ppm | -4,00 a +4,00 % | -3,00 a +3,00 % |
| DTMF | -1,25 a +1,25 % | -3,00 a +3,00 % |

Los de «sin corregir» que no llegan a 2,5 % fallarían en una parte de las radios, o según la temperatura. La prueba busca hasta 4 % sin corregir y hasta 3 % corregido, con un fallo de 200 ppm al medir el reloj.

`ecual` son los graves y agudos del altavoz (dos estantes de primer orden, 0,4 KB): [qué filtro lleva cada modo](../docs/SONIDO.md).

El motor de señal débil sigue él mismo el paso del emisor (su reloj de bit corrige la fase y el paso), y no pasa por `reloj_audio`: recibe a 12 000, 24 000 o 48 000 muestras por segundo.

`reloj_audio` devuelve el audio a 8000 muestras por segundo con interpolación cúbica. Hay que decirle cuánto se desvía el reloj; el plan es medirlo contra la hora del GPS durante un minuto y guardarlo con la temperatura. **Esa medida está por hacer.** SSTV no entra en la tabla: la prueba original pasa con ±0,4 %, así que también necesitará la corrección.

## VOR

`src/vor.c` y `src/vorid.c` son nuevos. El primero da el radial comparando los dos tonos de 30 Hz de la emisora; el segundo lee su identificación en Morse.

- **Sintético, en PC:** 0,1° de error en 120 radiales, y menos de 1° con ±3 % de error del reloj. Con ruido acierta o no da radial; nunca dio uno falso.
- **Necesita audio sin filtrar de 30 Hz a 10,5 kHz**, muestreado a 24 kHz. Con el audio de altavoz no hay radial, y dice cuál de los dos tonos falta.
- Un condensador en el camino del audio gira la fase: con un corte de 5 Hz serían 9,5°. Se corrige una vez en un sitio conocido (`vor_ajuste`).
- El convenio de fases es el del Anexo 10 de la OACI, citado de memoria: **se confirmará con un VOR real y el GPS**.
- Es una curiosidad técnica. **No sirve para navegar.**

### Identificación

WAVE-X+ la pasa por su decodificador de CW general. Medido con `analog.c` de la 2.1.14: **por debajo de 10 palabras por minuto no se engancha**, ni con señal limpia, porque toma los puntos lentos por rayas y las rayas por portadora. Un VOR va a unas 7.

`vorid.c` aprovecha lo que la norma fija: tono de 1020 ±50 Hz, dos a cuatro letras, y repetidas siempre igual. Lee cada pasada y, además, superpone las de los últimos 30 s.

| Señal frente a ruido en 2,7 kHz, 60 s a 7 ppm | 0 dB | -3 dB | -6 dB | -9 dB | -12 dB | -15 dB |
|---|---|---|---|---|---|---|
| `analog.c` 2.1.14 | 0 / 24 | 7 / 24 | 0 / 24 | 0 / 24 | 0 / 24 | 0 / 24 |
| `analog.c` tras la 2.1.14 (`an_cw_nav`) | 24 / 24 | 0 / 24, 10 mal | 0 / 24 | 0 / 24 | 0 / 24 | 0 / 24 |
| `vorid.c` | 24 / 24 | 24 / 24 | 24 / 24 | 24 / 24 | 23 / 24 | 8 / 24 |

La 2.1.14 acierta aquí si el indicativo sale en lo que ha escrito; las otras dos, si lo dan por confirmado.

- Solo da por segura la que lee igual **dos veces**. En dos horas de ruido, voz sintética y tono fijo: ninguna falsa.
- De 5,6 a 12,8 palabras por minuto y de 960 a 1080 Hz, sin fallos con señal limpia.
- `TEST` quiere decir emisora en mantenimiento: [la pantalla](../docs/img/vor_test.png) lo avisa y no da el radial por bueno.
- Todo es sintético: **falta oír un VOR real.**

Cómo se manejan en WAVE-X+ y qué haremos aquí: [DECODIFICADORES](../docs/DECODIFICADORES.md).

## Qué no se ha traído

| Qué | Por qué |
|---|---|
| Voz digital: DMR, YSF, P25, NXDN, D-STAR, M17 | Hace falta audio plano de buena calidad, y el BK4819 no tiene módem para transmitirla. DMR en la DM-32 lo hace un chip que aquí no existe. Los códecs AMBE e IMBE pueden tener patentes |
| Cifrado (`crypt.c`) | Decisión de Manuel |
| Emisión de SSTV y SSDV | Es transmisión: después de la puerta P3 |
| AIS por radio | Necesita 9600 baudios y un canal ancho y plano; en WAVE-X+ solo se lee por cable |

`analog.c` incluye también funciones para transmitir. **No están conectadas a nada**, y el enlazador descarta lo que no se usa.

**Lo que la radio ya no toma de las copias.** `afsk.c` (el APRS de 1200 a 8 kHz) y `fsk48.c` (FSK 4800) siguen copiados, con sus pruebas, pero la emisora no los lleva: el APRS de 1200 y los FSK se reciben con `afsk12`, y la línea de FSK para emitir se arma en `emisora/src/modem.c` (la prueba de la emisora comprueba que es, bit a bit, la de `fsk48.c`). Con eso y con la copia nueva, la radio entera baja 3,1 KB de flash y 7,3 KB de RAM.

**El APRS de 300 bd es propio desde la copia de WAVE-X+ 2.1.24** (`src/afsk300.c`): WAVE-X+ lo retiró en su 2.1.22 y aquí hace falta para la onda corta. Sale de su `afsk.c`, con tres cambios que pedía el ruido de fondo: el corte entre los dos tonos a media altura entre el pico y el valle, un reloj de bit que corrige menos de cada vez, y el arreglo de bits solo en los dudosos. Con la prueba de `test/afsk300.c` (ruido también antes y después de la trama), de 40 tramas:

| Ruido (valor eficaz, en veces la amplitud del tono) | 0,2 | 0,3 | 0,4 | 0,5 | 0,6 | 0,7 | 0,8 |
|---|---|---|---|---|---|---|---|
| Señal sobre ruido en los 4 kHz del audio | 11 dB | 7 dB | 5 dB | 3 dB | 1 dB | 0 dB | -1 dB |
| `afsk300` | 40 | 40 | 39 | 39 | 31 | 14 | 1 |
| El de WAVE-X+ (commit d38c600) | 6 | 0 | 0 | 0 | 0 | 0 | 0 |

Aguanta la emisora 40 Hz fuera de frecuencia (el de antes, ninguna de 10 a -40 Hz) y el reloj de audio un 1 % rápido o lento (el de antes, nada con el reloj un 0,5 % rápido). Solo con audio hecho a propósito: **no hay grabaciones reales de 300 bd con las que medirlo**.

Todo ello está conectado a la lógica de la emisora: [el módem del modo APRS](../docs/MANEJO.md#el-módem-del-modo-aprs).

## Autoría

GPL-3.0-or-later. Cada archivo conserva su cabecera. `src/afsk300.c` parte de `afsk.c` de WAVE-X+, con los correladores de WaveX. `sstv.c` parte de PicoSSTV (Jonathan P Dawson, MIT); `pocsag.c`, según su cabecera, de Portsdown 4 y HTMOD; `dsc.c` sigue el decodificador de SDRangel (Jon Beniston M7RCE, GPL-3.0-or-later); `ssdv.c` usa el formato y las tablas de Philip Heron (GPL-3.0-or-later) y `rs8.c` es de Phil Karn KA9Q (LGPL); `sgp4.c` sale del modelo publicado en Spacetrack Report No. 3.
