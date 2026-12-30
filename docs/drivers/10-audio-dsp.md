# 10 · Audio y DSP

> **Es la mayor incógnita del proyecto.** De ella dependen los filtros propios, el reductor de ruido, el decodificador CW, VOR, SAME y EPIRB 406.

## Lo que se sabe [B]

- El audio del BK4819 es **analógico**: chip → conmutador U501 → volumen (potenciómetro) → amplificador → altavoz. No pasa por el MCU.
- El BK4819 no documenta salida digital de audio.
- El SI4732 tiene salida digital (pines 1, 2 y 16), pero **no sirve en esta radio**: arranca con cristal, que ocupa el pin 2, y así el chip solo admite salida analógica [A] (AN332). El MCU tiene tres I2S.
- El ADC de fábrica solo lee batería y teclas.

## PA5: medido en la radio de Manuel (2026-12-29) [A]

**PA5 recibe el audio del receptor.** Diagnóstico `dd9e71fb…`, BK4819 A en 145,500 MHz FM y 25 kHz, PA5 sin polarizar (`P0`), 2048 muestras a 8 kHz. Señal de un DM-32 a pocos metros con las antenas puestas.

| Condición | RSSI sin calibrar | rms en PA5 (cuentas) | Media |
|---|---|---|---|
| Audio del chip cortado (`Z0`), canal vacío | −83 | 8–12 | 1458–1650 |
| Audio abierto, canal vacío (soplido de FM) | −83 | 214–236 | 2037–2672 |
| Portadora sin modular | +13 | **17,7** | 2758 |
| Portadora con silbido al micrófono | +16 | **64,2** | 2934 |
| Portadora con CTCSS de 100 Hz | +13 | sin tono a 100 Hz | — |

- **PA5 sigue a la salida de audio del BK4819:** `Z0`/`Z1` (registro `0x47`) la calla y la abre, y una portadora silencia el soplido (de 220 a 18).
- **El audio de voz llega 11 dB por encima del fondo con portadora** (64 frente a 18 de rms) y sin recortar. Es un nivel bajo para 12 bits (unas ±120 cuentas): se podrá subir con el volumen del chip (`0x48`, fijo en `0xB3A8` en el diagnóstico).
- **El CTCSS no pasa:** el filtro de graves del chip lo corta. El subtono lo detecta el BK4819 por dentro, así que con este audio no se puede leer **audio plano**; queda por probar si se puede quitar ese filtro.
- **El punto de reposo cambia** (de 1450 a 2930) según el audio esté abierto y según el nivel: los decodificadores tienen que quitar la media en cada bloque, como ya hace `rt880_diag.py`.
- Falta medir: la respuesta en frecuencia (300–3000 Hz con tonos conocidos), el audio sin filtro de graves ni desénfasis, y el muestreo a 12 y 24 kHz.

## El camino completo, según el esquema (F35) [A]

BK4819 A → U501 (lo gobierna PC4; en bajo, a la línea) → **R500 (4,7 kΩ) y C511 (27 nF)** → C510 (100 nF) → línea **AUDIO** → potenciómetro de volumen (10 kΩ) → amplificador. PA5 cuelga de AUDIO por C583 (100 nF) y R565 (47 kΩ). Los dos están montados en la radio de Manuel: el audio llega.

1. **Hay un paso bajo en la placa, además del desénfasis del chip.** Calculado con esos valores, respecto a 1 kHz: −2,6 dB a 2200 Hz, −4,3 a 3000 y −7,6 a 4800. Por abajo, −2 dB a 100 Hz y −10 a 30 Hz. **PA5 nunca tendrá audio plano**, pero es un filtro de primer orden: se puede compensar con números.
2. **El APRS llega con doble desénfasis**, el del chip y el de la placa. Con `0x2B` (bits 10, 9 y 8 a 1) el chip deja de recortar y queda solo el de la placa: menos desnivel entre 1200 y 2200 Hz. **La emisora ya lo hace en APRS 1200** (en FM de voz, no); falta medirlo en la radio (`rt880_diag.py plano`).

   Simulado en el PC con un modelo del receptor (FI de 18 kHz, filtros del chip, esta placa, ADC de 12 bits a 12 kHz con 10 cuentas de ruido y el decodificador de la emisora; 300 tramas por casilla). CNR: portadora sobre ruido en 12 kHz.

   | Emisor | CNR | Chip normal (`0xC000`) | Plano (`0xC700`) |
   |---|---|---|---|
   | sin preénfasis | 30 dB | 300 | 300 |
   | | 9 dB | 271 | 286 |
   | | 8 dB | 122 | 181 |
   | | 7 dB | 2 | 5 |
   | con preénfasis | 30 dB | 300 | 300 |
   | | 9 dB | 223 | 237 |
   | | 8 dB | 41 | 45 |
   | | 7 dB | 0 | 0 |

   Con señal buena no cambia nada; con señal débil saca más, sobre todo de los emisores sin preénfasis. Es **una fracción de dB**, no un salto: los siete decisores ya compensaban casi todo el desnivel. Quitar el paso bajo del chip no empeora por el plegado: dejándolo puesto sale igual o algo menos. **Es un modelo, no una medida.**
3. **El nivel en PA5 puede depender del volumen** [H]. El cursor carga la línea con R541 (2,2 kΩ): del mínimo al máximo salen unos 8 dB menos. Las medidas de PA5 han de decir dónde estaba el mando; para decodificar, mejor bajo.
4. **Hay camino de PA5 al modulador del chip B** [H]: AUDIO → C510 → R500 → U501 (con PC4 en bajo) → R545 → micrófono de B. Con A callado, el DAC de PA5 podría modular a B: es la vía para FSK 4800 y 9600. Al modulador de **A** no llega; el suyo sale del micrófono o de la placa hija (CMX868), según PC3. A medir con carga artificial.

El esquema es de la UV-98 V2 (abril de 2025), la misma placa principal con otra placa hija: ahí PB4 y PB7 tienen otro uso (DCS-DET y EAR DET) que en la 880G.

## La vía posible: PA5 [H]

Escrito antes de tener el esquema y de medir PA5. Pendiente de comprobar:

- Punto de reposo: el condensador bloquea la continua y no se conoce la polarización.
- Amplitud, ancho de banda y saturación.

Comprobado con la hoja del MCU [A]: los 47 kΩ **no impiden** el muestreo. El condensador interno es de 10 pF y con el ADC a 12 MHz basta un tiempo de 92,5 ciclos (7,7 µs, unas 16 constantes de tiempo), muy por debajo de los 125 µs que hay entre muestras a 8 kHz. El problema sigue siendo la **polarización**: el ADC solo mide entre 0 y la referencia, y tras el condensador la señal oscila alrededor de un punto desconocido.

La frecuencia de muestreo tendrá hasta un ±2,5 % de error por el oscilador interno (ficha 01). **Medido en PC: así fallarían siete de los nueve decodificadores probados**, y POCSAG, CTCSS y DSC ya con un 0,25 a 0,5 %. La corrección está hecha (`core/src/reloj_audio.c`) y con ella pasan todos; necesita medir antes el reloj contra el GPS. [Tabla](../../core/README.md).

**Capturar no es lo mismo que filtrar.** Aunque PA5 funcione como entrada, sería un solo pin para entrar y salir:

| Función | ¿Bastaría con PA5 como entrada? |
|---|---|
| Decodificar CW, SAME | sí, si el nivel es suficiente |
| Espectro de audio, *waterfall* | sí |
| VOR | solo si pasan el tono de 30 Hz y la subportadora de 9960 Hz; hay que muestrear a 24 kHz ([decodificador](../../core/README.md#vor)) |
| EPIRB 406 | dudoso: hay que medir la banda y la fase |
| Filtro CW, notch, reductor y **ecualizador** en el altavoz ([qué lleva cada modo](../SONIDO.md)) | **no**, sin otra salida o una modificación de la placa |

## Prueba propuesta

1. Diagnóstico **solo RX**: 2048 muestras a 8 kHz de PA5, volcadas por el cable.
2. Tres condiciones: squelch cerrado, portadora sin modular y tonos de 300, 1000 y 2500 Hz. Para el VOR, además, 30 Hz y 9960 Hz a 24 kHz.
3. Válido si el tono aparece limpio, sin recorte, y el teclado sigue respondiendo.

Además hay que saber si llega audio **plano**, sin el filtro de graves ni el desénfasis: DSC, 406 MHz, POCSAG, FLEX, FSK 4800 y 9600 y CTCSS lo necesitan. CW, SAME, APRS, DTMF y SSTV funcionan con el audio de altavoz.

**Lo que pide ya la lógica de la radio** (`emisora/src/modem.c`, probado en el PC con audio hecho a propósito):

| `mando_sintonia().dec` | Audio que hay que dar a `modem_audio()` |
|---|---|
| `DEC_APRS12` | el del discriminador del BK4819 a **12 000 muestras por segundo**, sin filtro de graves (los tonos son de 1200 y 2200 Hz: hace falta de 900 a 2500 Hz). Mejor plano; con desénfasis también vale. Es el APRS de 1200 con señal débil (`core/src/afsk12.c`), a la vez que el CMX868 |
| `DEC_APRS300` | el del receptor de onda corta en USB, a 8000 muestras por segundo. Filtro de 2,2 kHz o más ancho: los tonos son de 1600 y 1800 Hz. Decodificador propio (`core/src/afsk300.c`), 4 % del procesador; aguanta el reloj del conversor un 1 % fuera |
| `DEC_APRS48` | el del discriminador del BK4819 **sin** filtro de graves, de agudos ni desénfasis, a 24 000 muestras por segundo. Lo lee el mismo motor de señal débil (`g3ruh_muestras()` en `core/src/afsk12.c`) |
| `DEC_APRS96` | el mismo, a 48 000 muestras por segundo y **plano hasta unos 5 kHz**, con el filtro de canal de 25 kHz |

Las tramas se recogen en el bucle principal (`modem_saca`); `modem_audio()` puede llamarse desde la interrupción del conversor.

**`DEC_APRS12` y `DEC_APRS96` son los decodificadores más caros de la radio.** A 48 MHz, contando 1,5 ciclos por instrucción: el de 1200, 40 % de media y 42 % en el peor bloque de 10 ms; el de 9600, 45 % y 59 %; a 150 MHz, la tercera parte. Dentro de `modem_audio()` van también las pruebas de bits dudosos de las tramas que no cuadraron, a trozos: como mucho lo que cuesta leer 33 bits por muestra que entra a 1200, 6 a 4800 y 3 a 9600. Si la placa no puede dar ese audio o ese tiempo, no llama a `modem_audio()`: el APRS de 1200 se queda con el CMX868, como hasta ahora, y los FSK no se reciben. Una trama que el procesador ha tenido que arreglar sale después de acabar: 1,3 s a 1200, 0,32 s a 4800 y 0,16 s a 9600 (espera por si era un pedazo de otra que llega entera). La misma trama leída por los dos caminos entra una sola vez (`mando_oida()` para el chip; plazo `MODEM_DOBLE_MS`).

**El reloj del conversor.** El motor sigue el paso del emisor: a 1200 aguanta que las muestras lleguen hasta un 2,5 % rápidas o lentas, y en FSK un 1,5 %. No hace falta corregir el reloj para estos tres (el de 300 bd aguanta un 1 %: si el oscilador se va más, por `reloj_audio`) (`reloj_audio` es para 8000 muestras por segundo y no vale aquí). Si el oscilador interno se va más de un 1,5 %, para el FSK habrá que medir el desvío (contra el GPS) y ajustar el paso del conversor.

**Y para emitir en FSK** (4800 y 9600): cuando `mando_tic()` da una trama y el módem de esa frecuencia es `MD_FSK4800` o `MD_FSK9600`, la placa:

1. Prepara la trama con `modem_tx_pon()`, con el ajuste *APRS > FEC* (`aj.fec`), y sube el transmisor **sin modulación de voz**: micrófono, preénfasis, limitador, filtro de graves y subtonos, fuera.
2. Saca las muestras de `modem_tx_muestras()` por el conversor, a `modem_tx_hz()` por segundo (24 000 o 48 000), directas al modulador. `MODEM_TX_PICO` ha de dar la desviación de `modem_tx_desvio()`: 1,2 kHz a 4800 y 3 kHz a 9600. Ya llevan el filtro gaussiano (BT 0,5) y 100 ms de banderas delante.
3. Cuando no quedan muestras, baja el transmisor.

El camino al modulador ha de ser plano desde unas decenas de hercios hasta 5 kHz. **Según el esquema, solo hacia el chip B** (arriba, punto 4), y no es plano: habrá que compensarlo y medirlo.

F2 ya tiene una herramienta equivalente (MIT), sin resultados publicados en su repositorio.

## Mientras tanto

La calidad de audio se trabaja en los chips: respuesta del BK4819 (`0x54`, `0x55`, `0x75`), compansor, ancho de banda, y filtros y *soft mute* del SI4732. La interfaz **no mostrará** filtros propios como disponibles hasta que lo estén.
