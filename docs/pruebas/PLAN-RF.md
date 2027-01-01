# Plan de medida de RF: RT-880G y DM-32

Cómo medir la **sensibilidad de RF** de las dos radios con un generador, siguiendo los métodos de ETSI y en las mismas condiciones para las dos. La [comparativa de APRS](APRS-RT880G-DM32.md) mide solo los decodificadores con el audio ya demodulado; esto mide la cadena entera, desde la antena. **Nada de esto se ha hecho todavía.**

Se sigue el método de las normas, sin buscar ningún certificado: el objetivo es poder comparar las dos radios entre sí y con lo que piden las normas.

## Normas

Se descargan gratis de `etsi.org/deliver/etsi_en/`, pero ETSI no permite reproducirlas: **no van al repositorio**. Aquí se citan su número, su versión y el apartado.

| Norma | Versión | Para qué |
|---|---|---|
| EN 300 086 (emisoras del servicio móvil terrestre con conector de RF, voz analógica) | V2.1.2 (2016-08) | sensibilidad de FM, selectividad, bloqueo, intermodulación |
| EN 301 025 (emisoras marinas de VHF con DSC de clase D) | V2.1.1 (2015-12) | la sensibilidad del receptor DSC del canal 70 y su señal de prueba |
| TR 100 028 | — | la incertidumbre de las medidas (la cita la EN 300 086; sin leer) |

## Unidades

Las normas dan los niveles en **dBµV de f.e.m.** (la tensión del generador en circuito abierto). Con 50 Ω en los dos lados, a la radio le llega la mitad de esa tensión:

| f.e.m. | En la entrada de la radio | Potencia |
|---|---|---|
| 0 dBµV | −6 dBµV | −113 dBm |
| +6 dBµV (2 µV) | 0 dBµV (1 µV) | −107 dBm |
| +12 dBµV | +6 dBµV | −101 dBm |

Muchos generadores muestran la tensión en la carga (`pd`), no la f.e.m.: hay que mirar cuál, porque son 6 dB de diferencia.

## Material

- Un generador de RF con FM, salida de 50 Ω y **entrada de modulación externa** (para meter el audio de APRS y de DSC). Atenuadores por pasos si el generador no baja de −120 dBm con precisión.
- Medidor de SINAD con filtro psofométrico (UIT-T O.41), o el PC con la tarjeta de sonido y un programa que lo calcule.
- Un cable con conector SMA para cada radio, y un atenuador de **30 dB y 5 W en serie** que proteja el generador si alguien pulsa la PTT.
- Alimentación a la tensión nominal de la batería. Sala entre +15 y +35 °C, que es lo que la EN 300 086 llama condiciones normales (5.3.1).
- Con niveles tan bajos, la señal se cuela por la carcasa: el generador lejos, cables apantallados, y comprobar que con la salida apagada la radio no recibe nada.

**Seguridad.** La RT-880G con el diagnóstico 0.0.1 no puede transmitir. La DM-32 sí: bloquear la PTT o el canal antes de conectarla, y mantener siempre el atenuador de protección.

### Lo que hay en el taller (Manuel, 2026-12-31)

| Qué | Datos del fabricante | Sirve para |
|---|---|---|
| *(pedido)* **Atenuadores Nooelec** (juego 100815), SMA en línea de 50 Ω | 1, 2, 3, 6, 10 y 20 dB: de 1 a 42 dB en pasos de 1. ±0,1 dB hasta 3 GHz, ±0,4 dB hasta 6 GHz; ROE menor de 1,2; **2 W como máximo** | la linealidad del S-meter y la tabla de ganancia; saber si el receptor se satura |
| *(pedido)* **tinySA Ultra+ ZS407** | generador senoidal de 0,1 a 900 MHz (`barrido.py` lo usa hasta 800), de **−115 a −19 dBm** de 1 en 1, ±2 dB hasta −72 y menos exacto por debajo; AM y FM con tono; se maneja por USB. De analizador: 0 dBm como máximo aconsejado, +6 absoluto, ±5 V, y mejor por debajo de −25 dBm. No hace las dos cosas a la vez, ni tiene entrada de modulación (APRS y DSC, no) | barrido automático con `tools/barrido.py`; potencia y armónicos al transmitir, con unos 70 dB de atenuadores |
| *(pedido)* **LiteVNA 67** (Zeenko) | analizador vectorial de 50 kHz a 6,3 GHz, dos tomas **N hembra**; más de 70 dB de margen por debajo de 3 GHz (más de 90 con *IF BANDWIDTH* a 225 Hz). USB de 5 V y hasta 2,5 A. **+10 dBm y 10 V de continua como máximo** (ficha de Eleshop; la guía no lo dice): **nunca con una radio que pueda transmitir** | la pérdida exacta del montaje (`--perdida`), los filtros, los cables y las antenas |
| *(pedido; llega hacia el 8-1-2027)* **Atenuador de potencia BECEN BC-AT50-01** | 50 W, continua a 3 GHz, conectores N macho y hembra, ±0,5 dB hasta 10 dB y ±1 dB desde 15 dB; valor en dB por confirmar en la etiqueta | medir potencia y armónicos al transmitir, siempre con otro atenuador detrás: con 30 dB, 10 W salen a +10 dBm y el RSPdx-R2 admite 0 dBm |
| **Dos atenuadores de 3 dB** y *DC block* | — | lo que hay hoy: 6 dB, para la prueba de saturación |
| **Flamingo+ FM** (Nooelec 100813) | supresor de 88–108 MHz, **+18 dBm (63 mW) como máximo**. Pérdida, leída de su gráfica: 70 dB de 90 a 102 MHz, 32 en 108, 23 en 110, 13 en 113, 9 en 115, 5 en 118, de 3 a 4 en 120, 2 o menos desde 125 | banda aérea por encima de 120 MHz; **no** en los VOR |
| BPF433 | paso banda de 433 MHz; sin hoja de datos | 70 cm |
| **LBE-1420** (Leo Bodnar), con GPS | onda cuadrada CMOS de 3,3 V y 50 Ω, de 1 Hz a 1,4 GHz. **+11 dBm** hasta 400 MHz y +10 hasta 1 GHz; en *Low Power*, **+6** y +5 dBm. Lleva continua: el *DC block*, lo primero | frecuencia exacta y nivel conocido, con los atenuadores |
| **RSPdx-R2** (SDRplay) con SDRconnect | medidor de potencia calibrado, con más de 100 dB de margen; ruido 2,6 dB en 100 MHz y 2,1 en 200; tres tomas (A y B hasta 2 GHz, C hasta 200 MHz); **0 dBm como máximo** seguido. Supresor de FM: más de 30 dB de 77 a 115 MHz y más de 4 dB en 144–148 | **la referencia de nivel**: medir el LBE-1420 y lo que llega por la antena |

> **Nada de esto con una radio transmitiendo.** La DM-32 y la RT-880G con el firmware de fábrica dan más de los 2 W de los atenuadores y mucho más de los 63 mW del filtro. Antes de unir una radio por cable, la PTT bloqueada.

**Hasta dónde se baja.** *Low Power* y 42 dB: **−36 dBm**, demasiado fuerte para la parte fina. Para bajar más, los **armónicos**: una onda cuadrada tiene en su armónico impar *n* 20·log₁₀(n) dB menos que en el fundamental. Con el generador en una fracción impar de la frecuencia:

| Generador | Armónico en 125,000 MHz | Con 42 dB, *Low Power* |
|---|---|---|
| 125 MHz | 1 | −36 dBm |
| 5 MHz | 25 | −64 dBm |
| 1 MHz | 125 | −78 dBm |
| 200 kHz | 625 | −92 dBm |

Son cuentas de una onda cuadrada ideal; la real cae algo más arriba en frecuencia, así que **se mide antes con el RSPdx-R2** (con 10 dB: el fundamental entra a la vez, y el RSPdx-R2 no admite más de 0 dBm). En 145,500 y 433,500 MHz vale 500 kHz (armónicos 291 y 867). Por debajo de unos −90 dBm, lo que se escapa por el aire empieza a contar: comprobar que, con el cable suelto, la radio no oye nada.

**Con solo 6 dB, el generador no se une a nada por cable**: en *Low Power* saldrían 0 dBm, el máximo del RSPdx-R2 y de las radios. La excepción es 70 cm con el BPF433 en medio, que para el fundamental: generador en 1 MHz y armónico 433.

**¿Se satura el receptor?** Un atenuador de 10 dB (o los dos de 3) entre la antena y la radio. Con saturación, los productos falsos bajan más que la señal (los de tercer orden, el triple de dB): el ruido baja y la estación se oye **mejor**. Sin saturación, se oye peor. Vale donde no llega el Flamingo+, como en los VOR.

**Nivel conocido, con el RSPdx-R2.** LBE-1420 → **30 dB** de atenuadores → RSPdx-R2 (así no se pasa de 0 dBm). En SDRconnect, el nivel de la portadora; más 30 dB, es la salida del LBE-1420. Después, el mismo cable y los mismos atenuadores a la RT-880G: lo que marque de más o de menos es la corrección de su `dBm`. Repetir en 125, 145,5 y 433,5 MHz: la salida cambia con la frecuencia.

**AM con una estación de verdad** (sin generador). ATIS en 125,650 MHz, *Squelch* a 0, `tools/traza.py` con una nota por tramo, un minuto cada uno: *AM filter* en *Auto*; en *Factory*; y las dos otra vez con el Flamingo+. En la traza, `af` ha de moverse con la voz. **Repetirlo con un sector de ruta** (control de área): en España muchos emiten desde varios centros a la vez con la portadora desplazada unos kHz (*offset carrier*), siempre en canales de 25 kHz. El filtro de *Auto* es más estrecho que el de *Factory* y ahí puede perder: si en la torre gana *Auto* y en ruta *Factory*, la causa es esa, y *Auto* necesita un filtro más ancho en los canales de 25 kHz. Lo mismo en el VOR de 113,000 con los 6 dB en lugar del filtro.

**Lo que llega por la antena.** La misma antena en el RSPdx-R2, con el supresor de FM **apagado** (también quita de 108 a 115 MHz): nivel del ATIS, de los VOR y de la emisora de FM más fuerte. Dice si hay señal de sobra y si la radio comercial puede saturar la RT-880G.

**Tabla de ganancia y S-meter.** Por cable, 125,000 MHz en AM, *Squelch* a 0, `tools/traza.py` con una nota por paso. Dos tandas, de 42 a 20 dB quitando de 2 en 2: con el generador en 125 MHz (de −36 a −14 dBm, escalones de ganancia de −60 para abajo) y en 1 MHz (de unos −78 a −56 dBm, de −18 a −40). `dBm` ha de subir lo mismo que se quita, sin saltos, mientras `gain` baja.

### Pérdidas, filtros y antenas con el LiteVNA 67

*Sin probar: sacado de su guía (diciembre de 2026).* Ajustes para todas: *STIMULUS*, el margen; *DISPLAY > IF BANDWIDTH*, 225 Hz; traza S21 en LOGMAG. Los cables, puestos antes de calibrar, y sin moverlos después.

**A · El BECEN solo**, sin adaptadores: entra directo en las tomas N.
1. Margen de 100 a 500 MHz. Un cable N macho–macho entre las dos tomas; *CALIBRATE*: OPEN, SHORT y LOAD en la toma 1, ISOLN con la carga en la 2, y THRU con el cable. Guardar en la 0.
2. Sin el BECEN, S21 ha de dar 0,0 dB (± 0,1).
3. El BECEN entre la toma 1 (su macho) y el cable. Apuntar 125, 145,5 y 433,5 MHz.

**B · El montaje entero**, el número de `--perdida`. Con adaptadores N–SMA y un latiguillo SMA en cada toma, calibrar uniendo las puntas con el empalme SMA hembra–hembra. Luego, en su lugar, todo lo que irá entre el tinySA y la radio, también su cable. S21 en la frecuencia de la prueba, sin el signo: −50,7 dB es `--perdida 50.7`.

**C · Filtros** (Flamingo+, BPF433), con la calibración de B: de 80 a 200 MHz el primero, de 300 a 600 el segundo. Guardar con *SD CARD > SAVE S2P*. Mirar 108, 113, 117,8, 125 y 145,5 MHz: hasta ahora solo hay la lectura de una gráfica.

**D · Antenas:** S11 en SWR, calibrado en la punta donde se enrosca la antena. Las de una portátil cambian mucho con la mano y sin la radio detrás: sirve para comparar unas con otras, no como valor absoluto. Ninguna otra antena transmitiendo cerca.

### Calendario (enero de 2027)

| Cuándo | Llega | Qué se puede hacer ya |
|---|---|---|
| Domingo 3 | los seis atenuadores Nooelec (1 a 42 dB, **2 W como máximo**) | Con el **LBE-1420** de fuente y el **RSPdx-R2** de medidor: nivel conocido por cable (abajo, «Nivel conocido»), linealidad del S-meter, a qué nivel abre el silenciador, y la AM con portadora en *Auto* y en *Factory*. **Sin emitir**: ningún equipo con PTT hacia los Nooelec |
| Desde el martes 5 | tinySA Ultra+ ZS407 y LiteVNA 67 | «Al recibir cada aparato», y después `barrido.py`: sensibilidad a 12 dB SINAD y a 20 dB psofométrico (−107 dBm), FM y AM. Con los Nooelec basta para recibir |
| Viernes 8 | atenuador BECEN BC-AT50-01 (de potencia) | lo que lleva un transmisor: tramas APRS del DM-32 por cable con nivel conocido, y más adelante la emisión de la RT-880G (potencia, armónicos, desviación) |

### Al recibir cada aparato

Antes de unir nada a una radio:

1. **LiteVNA 67:** *CONFIG > VERSION* y apuntar la versión de placa. Calibrar en sus tomas y comprobar: con la carga, S11 por debajo de −40 dB; con el cable de unión, S21 en 0,0 dB.
2. **BECEN y los seis Nooelec**, uno a uno, con el LiteVNA: los dB reales en 125, 145,5 y 433,5 MHz, escritos en una pegatina. El BECEN promete ±1 dB y los Nooelec ±0,1, menos de lo que afina el LiteVNA: apartar un Nooelec solo si se va más de medio dB, y repetir antes la calibración.
3. **tinySA ZS407:** su autoprueba (*SELF TEST*), con el cable que trae, y la versión de firmware (v1.4-266 o posterior).
4. **Comparar los generadores:** el tinySA a −30 dBm en 125 MHz contra el RSPdx-R2, y la frecuencia contra el LBE-1420. Las diferencias se apuntan aquí.
5. Después, el primer `barrido.py`.

### Barrido automático con el tinySA Ultra

`tools/barrido.py` manda al tinySA por USB, lee la radio (o las dos) y hace la tabla sola. *Sin probar con el aparato: las órdenes están sacadas de su código fuente.*

1. **PTT bloqueada.** tinySA (toma de RF) → **BECEN de 30 dB** → cable → antena de la radio, toma 1 en la RT-880G. Con las dos a la vez haría falta un divisor (su pérdida se suma); si no, una y después la otra.
2. La radio, en la frecuencia y el modo de la prueba. Para el SINAD, en FM y con DIAG abierta (RT-880G) o el medidor de SINAD (DM-32). *Squelch* 1 o más si se quiere saber dónde abre.
3. La tinySA-App, **cerrada**. Los puertos, en el Administrador de dispositivos.
4. Una de estas:

| Prueba | Orden |
|---|---|
| AM: S-meter, ganancia y silenciador | `py tools\barrido.py COM3 --gen COM7 --perdida 30 --mhz 125 --modo am` |
| FM ancha: sensibilidad | `py tools\barrido.py COM3 --gen COM7 --perdida 30 --mhz 145.5 --modo fm --desv 3000` |
| FM estrecha | lo mismo con `--desv 1500` |
| **AM: ¿sale audio?** | la de AM, una vez con *AM filter* en *Auto* y otra en *Factory* |

En la de AM, la columna `audio` (el `af` de la traza) es el tono de 1 kHz al 30 % tal como sale del receptor. Ha de ser casi igual en todos los niveles por encima del ruido: la ganancia automática lo iguala. Si con señal clara (`ruido` bajo) el audio no sube sobre el de «apagado», la AM no demodula; si sube y no se oye, el fallo está del receptor al altavoz. La receta que dé más audio y lo mantenga hasta más abajo, gana.

Son unos 4 minutos por barrido, de −49 a −130 dBm de 3 en 3. **La parte fina, solo la buena:** `--de -110 --a -128 --paso 1`.

Los pasos con `*` usan el tinySA por debajo de −72 dBm, donde es menos exacto. Para la sensibilidad conviene más atenuador (30 + 20 dB, `--perdida 50`): así el tinySA trabaja más arriba. La pérdida del montaje se mide antes con el LiteVNA 67 (apartado anterior) o, sin él, con el LBE-1420 y el RSPdx-R2.

## 1 · Sensibilidad de FM (EN 300 086, 8.1)

- **Señal:** tono de 1 kHz con el 60 % de la desviación máxima: ±1,5 kHz en canales de 12,5 kHz y ±3,0 kHz en canales de 25 kHz (6.1 y tabla 3).
- **Medida:** volumen al menos al 50 % de la potencia nominal. Empezar en +6 dBµV de f.e.m. y bajar hasta que el SINAD (SND/ND) sea de **20 dB**.
- **Límite de la norma:** +6,0 dBµV de f.e.m. como mucho, en condiciones normales (8.1.3). Son **−107 dBm** en el generador (1 µV en bornes de 50 Ω). El mismo límite pide la EN 301 178 al VHF marino portátil.
- **El medidor:** ponderación de la UIT-T O.41 y filtro de tono según el ETR 027 (2.2.3); el nuestro lo cumple ([MEDIDA-SINAD](../MEDIDA-SINAD.md#normas-que-usan-el-sinad)).
- **Además:** anotar el nivel a 12 dB de SINAD, que es el que dan los fabricantes de equipos de radioaficionado. No es de la norma, pero permite compararlo con las hojas de características.
- **Frecuencias:** 144,800 MHz (APRS), 145,500, 433,500 y 438,000 MHz. En las dos radios, en canal de 12,5 kHz y de 25 kHz.
- **RT-880G (diagnóstico):** `python3 tools/rt880_diag.py orden PUERTO F144800000 A1`, y el SINAD medido en la salida de audio.

## 2 · Sensibilidad de APRS

Adaptada del método de DSC de la EN 301 025 (10.1): una señal de datos conocida, y se cuentan los errores.

- **Señal:** el generador modulado en FM, ±3 kHz, con el audio de 200 tramas AFSK 1200 (`tools/tnc_bench/afsk_bench tx tramas.txt 0 aprs.wav`, las mismas tramas que en la comparativa). Si el generador tiene preénfasis, también con preénfasis.
- **Medida:** el nivel de f.e.m. con el que se leen el **50 %** y el **90 %** de las tramas, bajando de 2 en 2 dB y luego de 1 en 1.
- **DM-32:** las tramas que muestra WAVE-X+ en su lista de APRS.
- **RT-880G:** hasta que la emisora esté unida a la placa, se graba el audio de la radio en el PC y se decodifica con `afsk_bench rx`. Así se mide su RF y el decodificador de la radio, pero no el camino por el CMX868.
- **FSK 4800:** lo mismo, con el audio de `fsk_bench txl 4800` a ±1,2 kHz. Solo si el generador tiene modulación externa plana hasta unos 3 kHz.

**En el aire, sin instrumentos:** `tools/aprs_oidas.py` cuenta lo que oye la radio en 144,800 MHz, por forma (AX.25, FX.25, IL2P), con lo que hubo que corregir, el nivel y la distancia. Para comparar:

- **Antenas o atenuadores:** una nota por tramo, tramos de una hora como poco y a horas parecidas: el tráfico cambia.
- **Formas:** casi todo el tráfico va en AX.25. Para comparar las tres, un DM-32 con WAVE-X+ o un tracker con baliza fija, cambiando *FEC*, y el mismo número de balizas de cada una, con la señal tan floja que se pierdan algunas.
- El nivel de una estación solo vale si se oye directa; por un digipeater, es el del digipeater.

## 3 · Receptor DSC del canal 70 (EN 301 025, cláusula 10)

- **Señal de prueba (6.9):** canal 70 (156,525 MHz), modulación de fase con índice 2, subportadora de 1700 Hz con ±400 Hz de desplazamiento (1300 y 2100 Hz), 1200 baudios. Es una serie de llamadas iguales con un número conocido de símbolos de información.
- **Límite (10.1):** a **0 dBµV de f.e.m.**, y también a ±1,5 kHz de la frecuencia nominal, la tasa de error de bit tiene que ser **igual o menor que 10⁻²**.
- **Con varias señales**, con el BER igual o menor que 10⁻² en todas:

| Prueba | Señal útil | Señal molesta |
|---|---|---|
| Canal adyacente (10.3) | +3 dBµV | 73 dBµV a 25 kHz |
| Bloqueo (10.4) | +3 dBµV | 93 dBµV a entre ±1 y ±10 MHz |
| Intermodulación (10.5) | +3 dBµV | dos de 68 dBµV, a 50 y 100 kHz |
| Margen dinámico (10.6) | alternando 100 y 0 dBµV | — |

- **Adaptación:** los decodificadores de las dos radios dan llamadas, no bits. Se cuenta qué parte de los símbolos llega bien (6.10 explica cómo dividir la llamada en símbolos), o, más sencillo, qué parte de las llamadas llega entera.
- **Falta:** una herramienta que genere la señal de prueba en un `.wav` para la entrada de modulación del generador. El codificador de la app Android (`Dsc.kt`) se podría pasar a C.

## 4 · Selectividad y bloqueo de FM (EN 300 086, 8.4 a 8.7)

Necesitan dos o tres generadores. La señal útil va siempre a +6 dBµV de f.e.m.

| Prueba | Límite |
|---|---|
| Canal adyacente (8.4) | 60 dB (12,5 kHz) y 70 dB (20 y 25 kHz) |
| Respuestas espurias (8.5) | 70 dB |
| Intermodulación (8.6) | 65 dB en equipos portátiles; señales molestas a +25 y +50 kHz, y a +50 y +100 kHz |
| Bloqueo (8.7) | 84 dB, a ±1, ±2, ±5 y ±10 MHz |

Es lo que más depende del receptor de cada radio. Es interesante sobre todo en la RT-880G, que lleva dos BK4819 y puede recibir en dos bandas.

## Incertidumbre

La EN 301 025 da **±3 dB** para la sensibilidad a 20 dB de SINAD (tabla 2). La EN 300 086 da ±4 dB para las medidas con dos señales y ±3 dB para las de tres (tabla 12). Para comparar dos radios, la diferencia que cuenta es la que se mide con el mismo generador, el mismo cable y la misma tarde: así se quita la mayor parte de esa incertidumbre. Aun así, por debajo de 1 dB no hay que sacar conclusiones.

## Hoja de resultados

| Prueba | Frecuencia | Canal | RT-880G | DM-32 | Límite |
|---|---|---|---|---|---|
| FM, 20 dB SINAD | 144,800 MHz | 12,5 kHz | | | +6 dBµV f.e.m. |
| FM, 12 dB SINAD | 144,800 MHz | 12,5 kHz | | | — |
| APRS 1200, 50 % de tramas | 144,800 MHz | 12,5 kHz | | | — |
| APRS 1200, 90 % de tramas | 144,800 MHz | 12,5 kHz | | | — |
| FSK 4800, 50 % de tramas | 433,500 MHz | 25 kHz | | | — |
| DSC, BER ≤ 10⁻² | 156,525 MHz | 25 kHz | | | 0 dBµV f.e.m. |

Anotar también el generador y cómo se calibró, los cables, los atenuadores, la tensión de alimentación, la temperatura, y si el nivel es de f.e.m. o de `pd`.
