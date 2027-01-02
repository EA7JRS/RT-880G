# Manual de usuario · firmware EA7JRS para Radtel RT-880G

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later · [English version](MANUAL-EN.md)

Versión del firmware que describe: **0.0.6, preliminar, sin publicar**. La primera versión pública será la 1.0.0
([qué le falta](../CAMINO-1.0.md)). Este manual se actualiza con cada cambio del firmware.

Las marcas que verás:

- **Probado en la radio**: comprobado en una RT-880G de verdad ([COMPROBACIONES](../COMPROBACIONES.md)).
- **Sin probar en la radio**: funciona en el PC y en la emulación, aún no en el aire.

---

## Índice

1. [Qué es y qué no es](#1-qué-es-y-qué-no-es)
2. [Antes de empezar: copia de seguridad](#2-antes-de-empezar-copia-de-seguridad)
3. [Cargar el firmware](#3-cargar-el-firmware)
4. [Volver al firmware de fábrica](#4-volver-al-firmware-de-fábrica)
5. [Primeros pasos](#5-primeros-pasos)
6. [Teclas](#6-teclas)
7. [Recibir](#7-recibir)
8. [Radio FM comercial](#8-radio-fm-comercial)
9. [APRS](#9-aprs)
10. [GPS, mapa y hombre al agua](#10-gps-mapa-y-hombre-al-agua)
11. [Emitir](#11-emitir)
12. [Ajustes](#12-ajustes)
13. [Calibrar el cristal](#13-calibrar-el-cristal)
14. [La radio por el cable](#14-la-radio-por-el-cable)
15. [RT-880 sin GPS](#15-rt-880-sin-gps)
16. [Problemas y soluciones](#16-problemas-y-soluciones)
17. [Datos técnicos](#17-datos-técnicos)
18. [Licencia, garantía y apoyo](#18-licencia-garantía-y-apoyo)

---

## 1. Qué es y qué no es

Un firmware libre que sustituye al de Radtel en la RT-880G, con la interfaz táctica del ecosistema APRS LoRa+: APRS
con decodificador de señal débil, mensajería, mapa de estaciones, analizador de banda, radio FM con RDS y las mismas
normas APRS que el DM-32 con WAVE-X+, la app Android y los trackers.

**Hoy (0.0.6) la emisora solo recibe.** La emisión está cerrada en el propio firmware: la PTT dice `TX LOCKED` y no sale
nada. Se abrirá banda a banda tras medir potencia, desviación y armónicos ([sección 11](#11-emitir)).

El firmware **nunca escribe** el cargador de arranque de la radio ni la calibración de fábrica. Lo comprueban sus pruebas
en cada compilación.

> **Importante.** Cambiar el firmware puede dejar sin efecto la garantía y la declaración de conformidad del fabricante.
> El uso de la radio lo rige tu licencia y la normativa de tu país ([NORMATIVA](../normas/NORMATIVA.md)).
> Lo que no va destinado al público (la banda aérea, por ejemplo) no se puede interceptar sin autorización ni divulgar.

## 2. Antes de empezar: copia de seguridad

La flash externa de la radio guarda la **calibración de fábrica**, única de cada equipo. Si se pierde, no se puede bajar
de ningún sitio. Haz la copia con el firmware de fábrica puesto, **antes** de cargar nada:

```
pip install pyserial
python3 tools/rt880_copia.py puertos
python3 tools/rt880_copia.py leer PUERTO mi-radio
```

- `PUERTO`: `COM3` en Windows, `/dev/ttyUSB0` en Linux. Cable de **3,3 V**.
- Radio encendida normal, **sin** la PTT, en la pantalla de frecuencias. Tarda unos 15 minutos: no la toques.
- Solo vale si termina en **`COPIA VÁLIDA`**. Guarda la carpeta en dos sitios. Contiene datos personales: no la publiques.

Guarda también el firmware de fábrica (1.16) para poder volver:

```
python3 tools/rt880_copia.py radtel RT-880_Upgrade_V1_16_250915.zip RT-880-V1.16.bin
```

Detalle y mensajes de error: [COPIA](../COPIA.md).

## 3. Cargar el firmware

La radio tiene un cargador de arranque de Radtel. Para entrar en él: **radio apagada, cable puesto, mantén la PTT y
enciéndela**; suéltala. Desde ahí se carga de dos formas.

### Con el instalador web (Chrome o Edge)

1. Abre en Chrome o Edge el instalador: `rt880g-instalador-<versión>.html` de la release, o `instalador.html` del
   artefacto `rt880g-instalador` de la CI.
2. Sección **Firmware**: elige el modelo (RT-880G o RT-880 sin GPS) y el archivo `.bin`. De una release, añade también
   `SHA256SUMS` y `SHA256SUMS.sig`; la página comprueba la imagen y la firma antes de enviar nada. Una compilación tuya,
   márcala como «compilada por mí».
3. Escribe **CARGAR**, pulsa *Cargar el firmware* y elige el puerto. Tarda unos 85 s. No toques la radio ni el cable.
4. Al acabar, apaga la radio y enciéndela normal.

*Sin probar en la radio* (probado contra un cargador simulado). La primera vez, mejor por la línea de órdenes.

### Por la línea de órdenes

```
py tools\rt880_carga.py cargar COM3 rt880g-radio-0.0.6.bin --sumas SHA256SUMS --firma SHA256SUMS.sig
py tools\rt880_carga.py cargar COM3 rt880g-radio.bin --sin-firma        # una compilación de la CI o tuya
```

*Probado en la radio.* Si se corta a mitad, la radio no arranca pero el cargador sigue ahí: vuelve a entrar en él y repite.

### Las tres imágenes

| Imagen | Para qué |
|---|---|
| `rt880g-radio` | La emisora (este manual) |
| `rt880g-diag` | Diagnóstico: identifica los chips y escucha en FM ([DIAGNOSTICO](../DIAGNOSTICO.md)) |
| `rt880g-portadora` | Portadora de calibración del cristal ([sección 13](#13-calibrar-el-cristal)) |

## 4. Volver al firmware de fábrica

Igual que al cargar, con la imagen de Radtel:

```
py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin
```

Después de volver, **apaga la radio y enciéndela**: la emisora protege la calibración en el propio chip, y esa protección solo se quita sin alimentación.

El instalador web también la acepta: reconoce las imágenes de fábrica 1.12 a 1.16. *Probado en la radio.*

## 5. Primeros pasos

Al encender, la radio va a **Operación**: dos bandas, **A** (arriba) y **B**, con su frecuencia, modo y S-meter. La
activa es la que se oye y la que se mueve con ▲ ▼.

- **BACK** cambia entre A y B. **`#`** cambia entre VFO (frecuencia libre) y MR (memorias).
- **`*`** cambia de modo: FM, AM, LSB, USB, CW, APRS…, solo los que valen en esa frecuencia.
- **Paso:** USB, LSB y CW llevan el suyo, aparte del de FM: 100 Hz de fábrica, desde 10 Hz (*Step* en RADIO, estando en ese modo).
- **Banda aérea, canales de 8,33 kHz:** se teclea el canal tal como lo da la carta (118.010, 132.005…). Su número no es la
  frecuencia: la radio sintoniza la de verdad y la enseña debajo (`ON 132.0083`), y usa el filtro estrecho. Los acabados en
  .000, .025, .050 y .075 son de 25 kHz. Con *Step* en *8.33 kHz*, ▲ ▼ y SCAN pasan por todos los canales.
- **`ANT 2`** en la pantalla: esa señal entra por la segunda toma (radio FM comercial y onda corta). Todo lo demás, y toda la emisión, por la 1.
- **OK** abre el **menú F** (las funciones); **OK mantenida**, los **ajustes**.
- Para escribir una frecuencia: seis cifras (`145500` = 145,500 MHz), o con punto: `7` `#` `1` OK = 7,1 MHz.

Por el cable, a los 10 s de arrancar, la radio dice su versión, si guarda en la flash y si tiene GPS (`GPS: contesta`) o
no. La versión está también en el menú F, *SYSTEM > ABOUT*; las medidas de la radio, en [*DIAG*](#diag-las-medidas-de-la-radio).

### Cargar la batería

En la **base de carga**, con la **radio apagada**: luz roja, cargando; verde, terminado. Tarda unas 4 horas desde vacía. El
firmware no sabe que la radio está en la base, así que no puede avisarte. Al cargar el *firmware* por el cable, la
batería ya debe estar cargada.

## 6. Teclas

| Tecla | Corta | Mantenida |
|---|---|---|
| OK | elige o acepta; en Operación, menú F | ajustes (en lo demás, menú F) |
| BACK | vuelve; en Operación, A/B | a Operación, desde donde sea |
| ▲ ▼ | sintoniza, mueve la lista o cambia el valor | lo mismo, cada vez más deprisa; en Operación, **SCAN** |
| `*` `#` | izquierda y derecha; en Operación, modo y VFO/MR; al escribir, borrar y Aa1 | `*` bloquea y desbloquea el teclado |
| 1 a 4 | cifra | las cuatro funciones de debajo de la pantalla |
| Lateral central | A/B | BAND |
| Lateral inferior | abre y cierra la radio FM comercial | THEME (tema de color) |
| Alarma | la función elegida en KEYS | **hombre al agua** |
| PTT | hoy, `TX LOCKED` | — |

- Pulsación larga: 600 ms. Lo que esté pulsado al encender no cuenta.
- Las laterales y la alarma se cambian en *Ajustes > KEYS*. *Probado en la radio.*

## 7. Recibir

*Probado en la radio:* FM en VHF y UHF, silenciador, S-meter, SCAN, ARS.

### Bandas y receptores

- **De 18 a 620 MHz y de 840 a 1000 MHz**: el receptor principal (BK4819), por la antena de siempre.
- **Por debajo de 30 MHz** (onda larga, media y corta): el receptor de onda corta (SI4732), por la antena 2. **Aún no funciona en la radio**, salvo la FM comercial.

| Modo | Recibe | Emite (cuando se abra) |
|---|---|---|
| FM ancha y estrecha | sí | sí |
| AM | sí *(de 28 MHz arriba; en pruebas)* | en 10 m |
| LSB, USB | sí *(de 28 MHz arriba)* | en 10 m, si se demuestra que sale limpio |
| CW | sí *(de 28 MHz arriba)* | sí, en los tramos de telegrafía |

### Silenciador y S-meter

*Ajustes > RADIO > Squelch*: 0 (abierto) a 9. Es la lógica del DM-32 con WAVE-X+: abre por el ruido que mide el receptor,
aprende el nivel del canal vacío y cierra 240 ms después de irse la señal. Los niveles se han ajustado con un generador
de referencia (LBE-1420). Con el silenciador cerrado, el S-meter marca S0.

### VFO, memorias y paso

- *Ajustes > RADIO > Step*: el paso de sintonía, desde 10 Hz. USB, LSB y CW tienen el suyo.
- En MR, ▲ ▼ recorren las memorias.

### MDC-1200: quién ha pulsado

Muchos equipos profesionales mandan una ráfaga corta al pulsar o al soltar el PTT, con su número de unidad. En **FM
de voz**, la radio la lee y enseña unos segundos `MDC 6513 PTT start`: la unidad y la operación (*PTT start*, *PTT end*,
*Emergency*, *Radio check*, *Call alert*…; las que no tienen nombre, `op XX/YY`). Los nombres son los de WAVE-X+. Lo recibido **solo se muestra**: ninguna orden de MDC-1200 hace nada en esta radio.
Sin probar en la radio; probado con grabaciones reales ([MDC1200](../MDC1200.md)).

### VOR e ILS

De 108 a 117,975 MHz en AM, la radio lee la **identificación en Morse** de la emisora (tarda de 10 a 40 s, aunque el
silenciador esté cerrado). El **radial no sale**: pide un audio que en esta radio no llega al procesador. *En pruebas; no
sirve para navegar.*

### SCAN

En Operación, **▲ o ▼ mantenida** empieza a escuchar hacia arriba o hacia abajo: en VFO, por pasos dentro de la banda; en
MR, por las memorias. Para cuando se abre el silenciador y sigue 2 s después de irse la señal. Cualquier tecla lo para.
Con *Squelch* a 0 avisa y no empieza.

### ARS, desplazamiento automático de repetidores

En FM y VFO, al sintonizar una salida de repetidor de tu región IARU, pone sola el desplazamiento:

| Región | 2 m | 70 cm | 6 m | 10 m |
|---|---|---|---|---|
| 1 (Europa, África) | −0,6 MHz (145,600–145,7875) | −7,6 MHz (438,650–439,425) | −0,6 MHz | −0,1 MHz |
| 2 (América) | ±0,6 MHz, como el ARRL | ±5 MHz | | |
| 3 (Asia, Oceanía) | como Australia | −5 MHz | | |

Solo al cambiar de frecuencia: lo que pongas a mano se respeta. Se apaga en *Ajustes > FM > ARS*.

### Región IARU

*Ajustes > RADIO > Region*: **Auto**, 1, 2 o 3. Auto toma la de la posición del GPS (o la fija) y, sin ninguna, la del huso
horario. De la región salen los bordes de las bandas, lo que se puede emitir y el ARS.

## 8. Radio FM comercial

**Lateral inferior** (o menú F > FM). *Probado en la radio:* suena y busca emisoras.

| Tecla | Hace |
|---|---|
| ▲ ▼ | 0,1 MHz |
| OK | busca la emisora siguiente |
| cifras | la frecuencia: `999` o `1011` |
| `#` | guarda la emisora (hasta 10) |
| `*` | las guardadas |
| BACK | sale; el VFO vuelve a donde estaba |

Con RDS enseña el nombre, el tipo de programa, el texto y las emisoras de la misma cadena. *Ajustes > FM > FM traffic*:
avisa de los avisos de tráfico o cambia sola a la emisora que lo da. El nombre tarda unos segundos;
las otras emisoras de la cadena (EON), más, y solo si la emisora las manda. El RDS en la radio está *en pruebas*.

## 9. APRS

*Probado en la radio (2026-12-30):* una baliza en 144,800 MHz se decodifica y sale en la lista de estaciones. Falta medirlo
con señal débil.

En APRS el altavoz suena más agudo y con más soplido que en FM: el receptor va sin filtros de voz para que el
decodificador oiga mejor los tonos.

### Escuchar APRS

En VFO, `*` hasta **APRS**. En Europa, **144,800 MHz**. *Ajustes > APRS > Modem* elige el módem:

| Ajuste | Qué recibe |
|---|---|
| AFSK 1200 (de fábrica) | el APRS de siempre, con el decodificador de señal débil (siete decisores, más tramas que Dire Wolf) |
| FSK 4800 | el APRS FSK de los trackers APRS LoRa+ (Región 1: 432,500 MHz) |
| FSK 9600 | G3RUH 9600, de 400 MHz arriba |
| por debajo de 28 MHz | APRS de onda corta, 300 bd en USB (solo recibe). **Aún no funciona en la radio**: falta la banda lateral del SI4732 |

Se reciben siempre AX.25, FX.25 e IL2P; *APRS > FEC* solo dice cómo se emitirá.

### Estaciones

Hasta 24, la más reciente arriba; una emergencia, siempre la primera y en rojo. Cada una con distancia, rumbo, velocidad,
símbolo y por dónde ha llegado (DIRECT, por un digipeater, INET). OK abre su ficha; desde ella, GO TO.

### Mensajes

Se escriben a una estación, a un grupo o a un boletín (BLN, ALL, QST, CQ…). Cinco envíos (0, 30, 90, 210 y 510 s) hasta el
acuse. Hasta 67 caracteres. Hoy esperan en `WAITING TX`, sin gastar intentos, porque la emisión está cerrada.

### Balizas

*APRS > Beacon*: OFF, FIXED (cada N minutos), SMART (SmartBeaconing, según la velocidad y los giros) o SLOT (siempre al
mismo segundo de la hora UTC). Solo con posición del GPS buena y nunca con una vieja. Detalle: [BALIZAS](../BALIZAS.md).

### Avisos

- **Favourite ringer**: al oír una estación favorita.
- **Range ringer**: cuando cualquier estación entra en un radio que fijes, en km.
- **Voice Alert**: avisa de las estaciones que balizan con el subtono de tu región (136,5 Hz en la 1, 100,0 en la 2):
  están a alcance de voz en símplex.
- **Pop-up card**: tarjeta sobre cualquier pantalla al oír una estación por primera vez desde el encendido, o al llegar un
  mensaje. De fábrica, 5 s; una tecla la quita. El mensaje enciende también la pantalla.

## 10. GPS, mapa y hombre al agua

- **Mapa** (cuarta tecla de abajo): tú en el centro y las estaciones a escala, de 500 m a 500 km (`*` `#`). ▲ ▼ eligen
  estación y OK abre su ficha. Línea verde: por dónde has ido.
- **Hombre al agua**: **mantén la alarma**. Marca el sitio y abre la brújula con demora, distancia y minutos pasados.
  Para acabarlo, mantenla otra vez y confirma. Sigue activo aunque la radio se apague. **No avisa a nadie**: es una ayuda
  para volver al sitio, no una llamada de socorro.
- La hora del GPS es la única que vale para las balizas. Sin GPS, el reloj se pone con la **hora de una emisora de FM con RDS** (tarda dos o tres minutos): sale en **ámbar** en la barra, y DISP > reloj dice `TIME SOURCE  RDS`. En cuanto el GPS da la suya, manda la del GPS.

## 11. Emitir

**Hoy la emisión está cerrada** en todo el firmware: `TX LOCKED`. La 1.0.0 emitirá FM, APRS, CW y SSB tras medir en carga,
banda a banda. Lo que dirá la radio en cada sitio:

| Dónde | Qué dirá |
|---|---|
| 2 m, en el plan de la región | se emite |
| 70 cm | `TX UNTESTED` hasta medir los armónicos; con las medidas de fábrica hará falta un filtro paso bajo externo |
| 10 m (28,000–29,700 MHz) | CW en 28,000–28,070; FM en sus tramos |
| 17, 15 y 12 m | CW en 18,068–18,095, 21,000–21,070 y 24,890–24,915: `TX UNTESTED` hasta medir. Necesitarán un **filtro paso bajo externo** por banda ([ESPURIAS](../normas/ESPURIAS.md)) |
| CB-27 (26,960–27,410) | `CB: RX ONLY` hasta la conformidad con EN 300 433 ([CB27](../CB27.md)) |
| 6 m y 4 m | `NO TX: RADIO`: la radio no emite limpio ahí |
| fuera de las bandas de aficionado | `RX ONLY` |
| donde el plan no pone ese modo | `NO FM HERE`, `NO CW HERE`, `NO DATA HERE` |

**Telegrafía:** las dos laterales son el manipulador (vertical o yámbico A/B, de 10 a 30 palabras por minuto). Con
*CW > Practice* suena y no sale nada. Flancos suaves de 5 ms para no dar chasquidos.

## 12. Ajustes

**OK mantenida.** Doce grupos en orden alfabético. Para buscar, una pulsación por letra como en un teléfono (8-4-3-6 =
Theme). OK guarda y BACK deja el valor como estaba.

| Grupo | Ajustes |
|---|---|
| AM | AM filter (banda aérea), SW filter (onda corta) |
| APRS | baliza, indicativo, formato, FEC, módem, ruta, símbolo, avisos |
| AUDIO | AGC, Blanker, Noise reduction, Notch |
| CW | Auto space, Break-in, CW filter, CW offset, CW pitch, Keyer, Paddles, Practice, Sidetone, Speed, Weight |
| DISPLAY | Backlight, Compass, Key light, Theme, Time zone |
| EQUALIZER | Bass, Treble |
| FM | ARS, FM traffic, RPT shift, Tone, Width |
| KEYS | laterales, alarma y las cuatro de abajo |
| RADIO | Freq trim, Region, Squelch, Step |
| SSB | SSB filter |
| SYSTEM | About, Cable, Factory settings |
| WATCH | guardias, MMSI, VOR |

- **Backlight**: apaga la pantalla tras 5 s a 2 min (30 s de fábrica). Con ella apagada, la primera tecla solo la enciende. Apagada, la pantalla queda en reposo: mete menos ruido en el receptor y gasta menos batería.
- **Key light**: Off, On o With screen.
- **Los ajustes se guardan** solos a los 2 s de cambiarlos, y siguen al volver a encender. Con la batería por debajo de 7,0 V no se escribe nada: la radio dice *NOT SAVING: LOW BATTERY* y guarda al encenderla con la batería bien.
- *AM filter*: *Auto* (ancho, y estrecho en los canales de 8,33 kHz), *8.33 kHz* (siempre estrecho), o *Factory* (la AM como la hace la 1.16 de Radtel; de pruebas, para comparar).
- *AM filter* y *SSB filter* actúan de 28 MHz arriba (el chip tiene tres filtros: 1,7, 2,5 y 3 kHz). *SW filter*, *CW filter* y los de AUDIO y EQUALIZER se guardan pero aún no se oyen.

Lista completa: [MANEJO](../MANEJO.md#ajustes).

## 13. Calibrar el cristal

El cristal de la radio se va hasta ±2,5 ppm (±360 Hz en 145 MHz). Se corrige con *Ajustes > RADIO > Freq trim*, en
décimas de ppm.

1. Carga `rt880g-portadora`: un firmware aparte que solo emite una portadora sin modular **con el amplificador apagado**,
   en 144–146 o 430–440 MHz, 30 s como mucho.
2. `py tools\rt880_diag.py orden COM3 T145500000` y mide la frecuencia con un SDR enganchado a un GPSDO.
3. `py tools\rt880_diag.py ppm --nominal 145500000 --medida 145500029` te da el *Freq trim*.
4. Vuelve a cargar la emisora y pon ese valor.

Paso a paso: [CALIBRACION-CRISTAL](../CALIBRACION-CRISTAL.md). *Sin probar en la radio.*

## 14. La radio por el cable

Con la emisora cargada, la radio cuenta por el cable lo que oye:

```
py tools\traza.py COM3
am 125.000000 dBm -67 noise 17 glitch 0 snr 20 quiet 0 gain -34 af 12 sq 4 open
bc 98.000000 dBm -66 snr 29 rds 410 ok 402
```

| Palabra | Qué es |
|---|---|
| `fm`, `am`, `usb`, `lsb`, `cw`, `bc` | el modo; `bc`, la radio comercial |
| `dBm` | la señal, aproximada: sin calibrar |
| `noise` | el ruido que mide el receptor: de 60 para arriba, canal vacío; de 25 para abajo, señal clara |
| `glitch`, `snr` | otras dos medidas del chip |
| `quiet` | el canal vacío que ha aprendido en esa frecuencia (FM; en USB, LSB y CW, el suyo) |
| `gain` | cuánto ha bajado la ganancia (AM, USB, LSB y CW) |
| `af` | el audio que sale del receptor, eficaz, en cuentas del ADC (0 a 2047); también con el altavoz callado |
| `sq`, `open` / `shut` | *Squelch* y si está abierto |
| `ident` | las letras del VOR |

Entre medias salen otras líneas, cuando pasa algo:

| Línea | Qué dice |
|---|---|
| `aprs …` | una trama APRS recibida ([más abajo](#contar-estaciones-aprs)) |
| `mdc …` | una ráfaga MDC-1200: orden, argumento, unidad y estado |
| `acars …` | un mensaje de ACARS: frecuencia, matrícula, vuelo, etiqueta, sentido (`DN` del avión, `UP` de tierra) y texto |
| `clock: GPS`, `clock: RDS` | de dónde sale la hora, cada vez que cambia |
| `stack N of M` | la pila usada, en bytes, cada minuto |
| `norx …` | el receptor no está en marcha, y por qué: 1, no hay receptor para esa frecuencia; 2, el chip no sintoniza; 3, el modo |
| `reg …` | un registro del BK4819 que no devuelve lo escrito (para el diagnóstico de la AM) |

Es la misma línea que da la DM-32 con WAVE-X+ (*Cable = Debug log*), así que `traza.py` vale para las dos:

- **Las dos a la vez:** `py tools\traza.py COM3 COM5`.
- **Notas:** escribe algo («con filtro») y pulsa Intro: empieza un tramo.
- **Al acabar** (Ctrl+C), un resumen por tramo, y todo guardado en `traza-FECHA-HORA.txt`.
- **Resumen de una guardada:** `py tools\traza.py --lee traza.txt`.

**Medir con un tinySA Ultra** (de generador, por USB): `tools\barrido.py` baja el nivel solo y da la corrección del dBm, dónde abre el silenciador y la sensibilidad a 12 y 20 dB de SINAD.

```
py tools\barrido.py COM3 --gen COM7 --perdida 30 --mhz 125 --modo am
```

`--perdida` son los dB que hay en medio, atenuadores y cable. **PTT bloqueada y 30 dB o más de atenuador de potencia**: una radio transmitiendo quema el tinySA. Paso a paso: [PLAN-RF](../pruebas/PLAN-RF.md). *Probado solo con un tinySA simulado.*

### DIAG: las medidas de la radio

Menú F, cuarta página, `0`. Los mismos números sin cable, y además batería, reloj, GPS, si se guarda en la flash, pila libre y
por qué ha arrancado. En FM, con un generador con tono de 1 kHz en la antena, el **SINAD**, normal y psofométrico: la
sensibilidad es el nivel más bajo que da 12 dB. *Sin probar en la radio.*

![DIAG](../img/diag.png)

### Otras herramientas

- `rt880_diag.py sinad`: con el diagnóstico, mide la sensibilidad (SINAD) con un generador ([MEDIDA-SINAD](../MEDIDA-SINAD.md)).
- `rt880_diag.py plano`: con el diagnóstico, comprueba el audio sin filtros que usa el APRS
  ([DIAGNOSTICO](../DIAGNOSTICO.md#el-audio-plano-del-chip-aprs)).
- `rt880_diag.py informe`: con el diagnóstico, el informe de los chips de tu radio.

### Contar estaciones APRS

En modo APRS, la radio escribe por el cable una línea por trama, dos segundos y medio después de oírla:

```
py tools\aprs_oidas.py COM3
```

Dice quién es, si llegó en **AX.25**, **FX.25** o **IL2P**, si llegó entera (`clean`) o hubo que corregirla (`bits`, cambiando los bits dudosos; `fec`, con la corrección de FX.25 o IL2P), el nivel, la distancia y si se oyó directa. Al cortar con Ctrl+C da la cuenta por forma y por estación. Con una nota e Intro empieza otro tramo: sirve para comparar antenas o atenuadores. Todo se guarda en `oidas-FECHA-HORA.txt`. La distancia pide posición del GPS en la radio. *Sin probar aún en la radio.*

### AllStarLink: mandar un nodo desde el teclado

**ACARS** (menú F, página *NAV*, tecla 9). Los mensajes de texto entre los aviones y tierra, en AM. La radio escucha 131,725 MHz; `*` y `#` pasan a 131,525, 131,825 y 131,550. Arriba, los cuatro últimos (`DN` del avión, `UP` de tierra, matrícula, vuelo, etiqueta y hace cuánto); ▲▼ eligen uno y debajo sale su texto. Solo recibe, y hace falta estar cerca de un aeropuerto o de una ruta. No son mensajes destinados al público: no se pueden divulgar. Sin probar en la radio.

Menú F, página *SYSTEM*, tecla `#` (**ALLSTAR**). Un nodo de AllStarLink obedece órdenes en DTMF por su propia
frecuencia; esta pantalla las compone, con las mismas reglas que WAVE-X+:

![AllStarLink](../img/allstar.png)

| Orden | Lo que se manda |
|---|---|
| *Link* | `*3` y el número del nodo |
| *Monitor* (solo escucha) | `*2` y el nodo |
| *Unlink* | `*1` y el nodo |
| *Status* (qué hay enlazado) | `*70` |
| *Time* | `*81` |
| *Unlink all* | `*71` |

▲▼ eligen la orden; las cifras escriben el nodo; BACK borra una cifra; `*` y `#` pasan por los últimos nodos; OK la
manda. **Hoy no emite**: la emisión está cerrada, y la pantalla solo enseña lo que se mandaría (`TX LOCKED`). Los
últimos nodos se pierden al apagar, hasta que se puedan emitir.

### TNC KISS para programas de APRS

Con *Settings > System > Cable* en **KISS TNC**, el cable hace de TNC para PinPoint APRS, APRSIS32, YAAC, Xastir o
aprx: puerto serie del cable, **115200 baudios, 8N1**, modo KISS. La radio, en modo APRS.

- Las estaciones que oye la radio llegan al programa, también las recuperadas con FX.25 o IL2P.
- Lo que manda el programa **no se emite todavía**: la emisión está cerrada, y la pantalla dice `KISS: TX LOCKED`.
- En KISS la radio no escribe texto por el cable: para `traza.py` y `aprs_oidas.py`, volver a *Trace*.

Los detalles, en [KISS](../KISS.md). Sin probar en la radio.

## 15. RT-880 sin GPS

Misma placa base que la RT-880G, sin GPS ni módem en la placa hija. El firmware debería funcionar sin posición (la radio
dice `GPS: no contesta`) pero **no se ha probado en una RT-880**. Antes, carga el diagnóstico y guarda su informe. En el
instalador web, elige el modelo «RT-880 (sin GPS)».

## 16. Problemas y soluciones

| Qué pasa | Qué hacer |
|---|---|
| La carga se para con `87` o «no contesta» | Batería cargada; quítala 10 s; vuelve a poner el cable; reinicia el PC; repite en modo de carga |
| «Vuelve nuestra propia orden» | La radio no está en modo de carga: apágala y enciéndela con la PTT pulsada |
| Pantalla negra, LED verde **fijo** y las teclas no hacen nada | Está en modo de carga (se encendió con la PTT pulsada): apágala y enciéndela sin tocarla |
| Pantalla negra y destello verde cada 2 s | Está encendida, con la pantalla apagada para ahorrar: pulsa una tecla (*Backlight* cambia el tiempo) |
| La radio no arranca tras una carga cortada | Normal: el cargador sigue. Entra en modo de carga y repite |
| No se oye nada en un canal | Mira el modo (`*`) y el Squelch; con una señal fuerte el S-meter debe subir |
| El S-meter marca S0 con ruido | Es lo correcto: con el silenciador cerrado marca S0 |
| La radio FM comercial no suena | Lateral inferior otra vez; sube el volumen; antena en la toma 2. Si sigue, informe con `traza.py` |
| `TX LOCKED` al pulsar la PTT | La emisión está cerrada en esta versión |
| Al apagar se pierden los ajustes, o sale *NOT SAVING* | *LOW BATTERY*: carga la batería y vuelve a encender. *NO PROTECTION*: la flash no es Winbond o su protección no funciona; la radio no escribe nada ([GUARDADO](../GUARDADO.md)). *FLASH IN USE*: la zona tiene datos que no son nuestros |
| En Windows se cae el puerto | Cable directo al PC sin hub; desactiva la suspensión selectiva de USB ([COPIA](../COPIA.md#si-se-cae-el-puerto)) |

## 17. Datos técnicos

| | |
|---|---|
| Procesador | Artery AT32F423, a 120 MHz |
| Receptor principal | BK4819: 18–620 y 840–1000 MHz |
| Onda corta y radio FM | SI4732: 153 kHz–30 MHz y 64–108 MHz |
| Emisión de fábrica | 18–32, 136–174 y 400–520 MHz, ≤ 10 W (hoy cerrada) |
| Estabilidad de fábrica | ±2,5 ppm |
| Reloj del procesador | oscilador interno, afinado solo con el GPS a unos ±0,15 % (sin GPS, ±2 %) |
| Batería | RB-6D880, ion de litio, 7,4 V, 2400 mAh (17,76 Wh) |
| Pantalla | ST7789VW, 240×320 |
| Audio para APRS | PA5 a 12 kHz por DMA |
| Flash externa | 4 MB (W25Q32JV-IQ en la RT-880G; P25Q32SH en alguna RT-880); la calibración de fábrica nunca se escribe |

## 18. Licencia, garantía y apoyo

- Licencia **GPL-3.0-or-later**. Si das el firmware compilado a alguien, dale también acceso al código fuente.
- **Sin garantía.** Úsalo bajo tu responsabilidad.
- Errores y sugerencias: las *issues* del repositorio, sin adjuntar copias de la flash.
- Si te resulta útil: [paypal.me/ea7jrs](https://paypal.me/ea7jrs).
