# Manejo: teclas, menú F y ajustes

Código: [`emisora/gui/mando.c`](../emisora/gui/mando.c). Se prueba en el PC y en el navegador (`make -C emisora web` → `emisora/build/radio.html`). En la radio va desde la 0.0.2 ([`radio/`](../radio/README.md)), **solo en recepción**: lo probado allí está en [COMPROBACIONES](COMPROBACIONES.md); el resto, solo en el PC.

## Teclas

| Tecla | Corta | Mantenida |
|---|---|---|
| OK | elige o acepta; en Operación, menú F | en Operación y en el menú F, ajustes; en lo demás, menú F |
| BACK | vuelve; en Operación, A/B | a Operación, desde donde sea |
| ▲ ▼ | sintoniza, mueve la lista o cambia el valor | lo mismo, cada vez más deprisa; en Operación, SCAN |
| `*` `#` | izquierda y derecha; en Operación, modo y VFO/MR; al escribir, borrar y Aa1 | `*` bloquea y desbloquea; al escribir, borra todo |
| 1 a 4 | cifra | las cuatro teclas de abajo de la pantalla |
| Laterales y alarma | la función elegida en KEYS; en CW, las laterales son el manipulador (no en la RT-880G de solo recepción) | la función elegida en KEYS |

- Frecuencia: seis cifras (145500), o con punto (`#`) y OK: 7`#`1 OK = 7,1 MHz. `*` borra.
- Pulsación larga: 600 ms. Dos teclas a la vez no hacen nada. Lo que esté apretado al encender no cuenta.
- Laterales de fábrica, de arriba abajo: la **PTT**; la **central** (lateral 1), A/B y, mantenida, BAND; la **inferior** (lateral 2), abre y cierra la radio FM comercial y, mantenida, THEME. Se cambian en KEYS.
- **Luz:** *Backlight* apaga la pantalla tras 5 s a 2 min sin tocar nada (de fábrica 30 s; *Always on*, nunca). Con la pantalla apagada, la primera tecla solo la enciende. Una alerta también la enciende. Con la luz apagada, la pantalla queda **en reposo** (para su convertidor y su oscilador): menos ruido en el receptor y menos consumo; la imagen se conserva. *Key light*: la luz del teclado, *Off*, *On* o *With screen* (de fábrica).
- **SCAN:** en Operación, ▲ o ▼ mantenida empieza a escuchar hacia arriba o hacia abajo: en VFO, por pasos dentro de la banda; en MR, por las memorias. Para en cuanto se abre el silenciador y sigue 2 s después de que se vaya la señal. Cualquier tecla lo para, sin hacer nada más. Con *Squelch* a 0 pararía en cada canal: avisa y no empieza. También desde el menú F (SCAN).
- **ARS** (FM): al sintonizar en VFO una salida de repetidor de la región IARU, pone sola el desplazamiento: R1 2 m −0,6 MHz (145,600-145,7875), 70 cm −7,6 MHz (438,650-439,425), 6 m −0,6 MHz y 10 m −0,1 MHz; R2 según el ARRL (±0,6 MHz en 2 m, ±5 MHz en 70 cm); R3 como Australia, y 70 cm −5 MHz. Fuera, símplex. Solo al cambiar de frecuencia: lo que se ponga a mano se respeta. Se apaga en Ajustes > FM > ARS.
- La PTT va por otro camino. De momento solo avisa: TX LOCKED; en CW, que se manipula con las laterales.

## Menú F

Cuatro páginas: APRS, RADIO, NAV y SYSTEM. Cada función está en el sitio de su tecla, así que «OK y número» es siempre lo mismo. Mantener el número la pone en una de las cuatro teclas de abajo. Lo que dice SOON aún no está hecho.

- SCOPE está en la cuarta página, en `#`.
- STEP, TONE, OFFSET y SQL abren su ajuste: Step y Squelch en RADIO; Tone y RPT shift en FM.
- **El paso de USB, LSB y CW es aparte del de FM**: 100 Hz de fábrica, desde 10 Hz. Con la STEP en uno de esos modos se cambia el suyo; al volver a FM está el de FM. SCAN anda ahí de 1 kHz en 1 kHz por lo menos.

La cuarta tecla de abajo es MAP, como en la app.

## Mapa

Nosotros en el centro y las estaciones alrededor, a escala. No lleva fondo cartográfico.

- ▲ ▼ eligen estación (▲, la siguiente más lejana). OK abre su ficha, y desde ahí GO TO.
- `*` y `#` cambian el alcance: de 500 m a 500 km. Al abrirlo, se elige uno en el que caben tres de cada cuatro.
- Arriba dice cuántas estaciones quedan fuera.
- Línea verde: por donde hemos ido. Raya corta en una estación: hacia dónde va.
- Un nombre que taparía a otro no se escribe; el de la elegida, siempre.
- Con rumbo del GPS señala hacia dónde vamos; parados, un punto.

## Hombre al agua (MOB)

Mantener la tecla de alarma marca el sitio y abre la brújula con la demora, la distancia y los minutos que han pasado. También funciona con el teclado bloqueado o a medio escribir un mensaje.

- Mientras está activo, no se puede poner otro destino.
- Para acabarlo hay que mantener la alarma otra vez y confirmar.
- Se guarda: si la radio se apaga y se enciende, sigue activo.
- Si en ese momento el GPS no tiene posición, usa la última y lo dice: LAST KNOWN PLACE.
- **No avisa a nadie:** es una ayuda para volver al sitio, no una llamada de socorro.

## Radio comercial

FM, en la segunda página del menú F (o en cualquier tecla), abre su pantalla, como en el DM-32 con WAVE-X+: nombre de la emisora, tipo de programa, frecuencia, señal, el texto que manda y, debajo, código PI, cuántas frecuencias alternativas anuncia y las emisoras de su cadena (EON). Con un aviso de tráfico en el aire, el recuadro se pone en rojo.

| Tecla | Hace |
|---|---|
| ▲ ▼ | 0,1 MHz; en los extremos da la vuelta |
| OK | busca la emisora siguiente; cualquier tecla lo para |
| cifras | la frecuencia: 999 o 1011; `*` borra una cifra |
| `#` | guarda la emisora (hasta 10) |
| `*` | las guardadas: ▲▼ eligen, OK o su número sintoniza, `*` borra, BACK cierra |
| BACK | sale, y el VFO vuelve a donde estaba |

- El nombre solo sale cuando han llegado sus cuatro partes; antes, puntos. El porcentaje de abajo son los grupos RDS que llegan enteros.
- Al cambiar de emisora se empieza de cero.
- Si la frecuencia se sintoniza a mano en Operación (87,5 a 108 MHz), sale lo mismo en un panel.
- **Avisos de tráfico** (*Settings > FM > FM traffic*, como en WAVE-X+): *Off*, *Alert* (de serie: lo dice cuando empieza uno en esta emisora o en otra de su cadena, «TRAFFIC: MAR NEWS 95.4») o *Switch*: con el grupo 14B de otra emisora de la cadena (EON), va a su frecuencia enlazada (la del grupo 14A; si no la ha dicho, una alternativa), arriba sale «EON TRAFFIC», y vuelve cuando el aviso, ya oído allí, se apaga, o a los 3 minutos. Si se sintoniza otra cosa mientras tanto, se queda donde esté. Un programa de tipo 31 (*Alarm*) se dice siempre.
- El decodificador es el de WAVE-X+ (`rds.c`). Los grupos y la búsqueda los da el SI4732 (`radio/src/si_fm.c`); el RDS, desde la 0.0.5, **por probar en la radio**. En el simulador hay una emisora inventada en 98,0 MHz.
- Pendiente: el nombre junto a cada emisora guardada, cambiar sola a una frecuencia alternativa, y las bandas de América y Japón.

## DIAG

Menú F, cuarta página, `0`. Lo que mide el receptor (señal, ruido, *glitch*, SNR, ganancia o SINAD, canal vacío y silenciador) y el estado de la radio (batería, reloj frente al GPS, GPS, guardado, pila sin usar y por qué ha arrancado). Es el *Radio check* de WAVE-X+, con los mismos nombres. Mientras se ve no hay guardias: se mide solo la frecuencia del VFO. BACK sale.

## SCOPE

Menú F, cuarta página, `#` (o en cualquier tecla). La banda alrededor de la frecuencia del VFO: 101 puntos, barras con las unidades S, suelo de ruido, picos, cascada de las últimas 56 pasadas y una marca. Las memorias que caen en la ventana llevan una raya verde arriba, y su nombre sale al poner la marca encima.

| Tecla | Hace |
|---|---|
| ▲ ▼ | mueve la ventana un cuarto |
| `*` `#` | mueve la marca |
| 1 · 3 | más estrecho · más ancho: de ±50 kHz a ±2 MHz, centrado en la marca |
| 2 | escucha en la marca; otra vez, sigue barriendo |
| 4 · 6 | la marca, a la señal anterior · siguiente |
| 5 | centra la ventana en la marca |
| 7 | marca de referencia: diferencia en kHz y en dB con la marca |
| 8 | los picos se quedan (MAX) o bajan 1 dB por pasada |
| 9 | escala fija de −130 a −40 dBm, o la que sigue al ruido |
| 0 | pausa |
| OK | la frecuencia de la marca, al VFO |

- **Mientras barre no se oye nada**: hay un solo receptor. Para escuchar hay que parar en la marca (2).
- Solo de 18 MHz para arriba: la onda corta va por otro receptor.
- La pantalla solo cambia al acabar cada pasada, para no meter su ruido en lo que se mide.
- Lo que tarda una pasada depende de lo que tarde el nivel en asentarse tras cada salto: **sin medir en la radio**.

## El módem del modo APRS

El modo APRS del VFO (`*` en Operación) escucha con un módem u otro según la frecuencia y el ajuste *APRS > Modem*. Debajo de la frecuencia se lee cuál.

| Dónde | Módem | Qué es |
|---|---|---|
| de 28 MHz arriba, *Modem* en **AFSK 1200** (de fábrica) | AFSK 1200 | el APRS de siempre. Lo leen a la vez el CMX868 y el procesador, con un demodulador hecho para la señal débil; la trama que sacan los dos entra una vez |
| de 28 MHz arriba, *Modem* en **FSK 4800** | FSK 4800 | el APRS FSK de los trackers APRS LoRa+ a 4,8 kbps, como en el DM-32. Desviación de 1,2 kHz. En la Región 1, 432,500 MHz |
| de 400 MHz arriba, *Modem* en **FSK 9600** | FSK 9600 | el G3RUH de 9600 de siempre: el perfil FSK de fábrica de los trackers y el de otras emisoras. Desviación de 3 kHz y canal de 25 kHz. Por debajo de 400 MHz no cabe y se queda en AFSK 1200 |
| por debajo de 28 MHz | 300 bd USB · RX ONLY | APRS de onda corta: tonos de 1600 y 1800 Hz en banda lateral superior, por el receptor de onda corta. Diga lo que diga el ajuste. Aguanta la emisora 40 Hz fuera de frecuencia |
| *Modem* en **Off** | MODEM OFF | se oye como FM y no se decodifica ni sale nada |

- En onda corta se sintoniza la frecuencia de dial en USB: 10,1476 MHz en 30 m (la de todo el mundo), 7,0476 en 40 m y 14,0996 en 20 m (Europa; es la misma que 14,103 en LSB).
- **AFSK 1200 con señal débil.** El procesador escucha el mismo audio que el chip con siete decisores a la vez y, cuando una trama no cuadra, prueba a cambiar sus bits menos fiables. Con el [TNC Test CD de WA8LMF](pruebas/APRS-SENAL-DEBIL.md) saca más tramas que Dire Wolf en su mejor ajuste, limpio y con ruido, y con ruido fuerte hasta cuatro veces lo que un decisor solo, que es lo que da un chip. En la radio el audio llega al procesador por PA5 a 12 kHz (DMA); pasa en la emulación con una baliza, **falta probarlo en el aire**.
- **Los dos FSK reciben y emiten**, a cinco muestras por bit: 24 000 por segundo a 4800 y 48 000 a 9600. Los recibe el mismo motor de señal débil del AFSK 1200, con tres decisores y arreglo de los bits dudosos. El de 300 bd solo recibe; su decodificador es propio desde que WAVE-X+ retiró el suyo, y aguanta el ruido de fondo de la onda corta, que al de antes le hacía perder casi todo ([medidas](../core/README.md#qué-no-se-ha-traído)).
- **Corrección de errores** (*APRS > FEC*): AX.25 a secas (de fábrica), FX.25 con 16, 32 o 64 bytes de control, o IL2P+CRC. Son los mismos cinco, con los mismos nombres y el mismo orden, que en el DM-32 y en los trackers. Vale para AFSK 1200 y para los dos FSK. **Se reciben todos siempre**, sin elegir; el ajuste solo dice cómo se emite. Una trama que no cabe con corrección sale como AX.25: caben hasta 234, 218 y 186 bytes en FX.25 (16, 32 y 64) y hasta 249 en IL2P.
- **Para que te oigan con señal débil**, FX.25 con 64 bytes es lo que más aguanta: en la [prueba](pruebas/APRS-SENAL-DEBIL.md) llegan 198 tramas de 200 donde en AX.25 a secas llegan 35. Lo lee también quien no conoce FX.25, y cuesta el doble de tiempo en el aire. IL2P+CRC, que sale con su corrección al máximo (16 bytes de control por bloque, como Dire Wolf de fábrica), queda entre FX.25 con 32 y con 64 bytes a 1200 y ocupa menos tiempo; **a 4800 y a 9600 es lo que más aguanta**. Solo lo lee quien tiene IL2P. De fábrica sigue AX.25.
- Con IL2P, una trama que ha hecho falta corregir solo se da por buena si trae su CRC y cuadra: es la regla de los trackers desde la 5.5.10.
- **Contra Dire Wolf, a 9600** (`tools/tnc_bench/fsk_bench`). Lo que la radio daría al modulador, Dire Wolf lo lee en los cinco formatos. Al revés, de 100 tramas de Dire Wolf con ruido creciente (`gen_packets -B 9600 -n 100`):

  | Formato | La radio | Dire Wolf | Dire Wolf en su mejor ajuste (`-P + -F 1`) |
  |---|---|---|---|
  | AX.25 | 74 | 66 | 69 |
  | FX.25, 16 bytes | 69 | 67 | 71 |
  | FX.25, 32 bytes | 74 | 70 | 71 |
  | FX.25, 64 bytes | 78 | 74 | 75 |
  | IL2P (el de Dire Wolf, sin CRC) | 64 | 77 | 78 |

  Con el decodificador anterior (`fsk48.c`, de WAVE-X+) eran 54, 63, 67, 70 y 58. Con las tramas que emite la radio y ruido, la diferencia es mayor: 172 de 200 donde Dire Wolf lee 118 y el anterior, 34 ([tablas](pruebas/APRS-SENAL-DEBIL.md#fsk-de-9600-y-4800)). En IL2P sin CRC queda por debajo porque la radio no da por buena una trama corregida sin él.
- **Una baliza solo sale donde el plan de la región pone datos** que salen solos (144,800 MHz en la Región 1, 144,390 en la 2…) y la radio emite limpio. En un canal de voz, BCN dice `NO DATA HERE`; en 70 cm, `TX UNTESTED` hasta medir los armónicos. Es lo mismo que hace el DM-32.
- En el [simulador](../emisora/README.md) hay un velero en 10,1476 MHz y dos trackers en 432,500 MHz, a 4800 o a 9600 según el ajuste; el audio pasa de verdad por el decodificador.
- **Sin probar en la radio**, y de ella depende: que el audio del discriminador llegue al procesador **plano hasta unos 5 kHz** (si el BK4819 lo recorta como la voz, no hay 9600), y que haya un camino al modulador que no pase por el filtro, el preénfasis y el limitador del micrófono ([ficha 10](drivers/10-audio-dsp.md)). A 9600 el decodificador gasta el 45 % del procesador a 48 MHz (59 % en el peor momento), contado y no medido.

| | | | | |
|---|---|---|---|---|
| ![AFSK 1200](img/operacion_aprs.png) | ![FSK 4800](img/operacion_fsk4800.png) | ![FSK 9600](img/operacion_fsk9600.png) | ![300 bd](img/operacion_hf300.png) | ![Modem y FEC](img/ajustes_aprs_fec.png) |

### Avisos de lo que se oye

Cuatro ajustes del grupo *APRS* hacen que la radio avise de las estaciones que oye, cada uno como en los Yaesu (FT5D / FTM-400):

- **Favourite ringer** (el *CALL RINGER* de los Yaesu): avisa al oír una estación marcada como favorita. La misma no vuelve a avisar en diez minutos.
- **Range ringer** (el *RNG RINGER*): avisa cuando **cualquier** estación entra dentro de un radio en kilómetros que fijes (0 lo apaga). Necesita posición propia del GPS; no vuelve a sonar mientras la estación siga en rango, y vuelve a avisar si sale y entra.
- **Voice Alert**: la baliza sale con un subtono CTCSS y la radio avisa de las estaciones que oye con ese mismo tono, que están en **alcance simplex de voz**. El subtono va **por región IARU**: 136,5 Hz en la Región 1 (Europa, en 144,800 MHz), 100,0 Hz en la Región 2 (América) y el que se elija en *Voice Alert tone* en la Región 3 (136,5 por defecto). En la 1 y la 2 es fijo. Al oír el breve ruido de un paquete se puede llamar por voz en 144,800 y pasar a una frecuencia de fonía (QSY) para no cargar el canal de datos; conviene añadir «VA» al comentario para que los demás lo sepan.
- **Pop-up card**: una tarjeta emergente sobre cualquier pantalla al oír una estación por primera vez (coloreada por clase: posición en verde, objeto o ítem en ámbar, estación meteorológica en cian) y al llegar un mensaje (en azul); una emergencia conserva su ventana roja. Dura lo que se fije (*Off / 3 / 5 / 10 s / Hold*; de fábrica, 5 s) y una tecla la descarta (esa pulsación no hace nada más). Un mensaje enciende la pantalla si estaba apagada; una estación nueva, no. «Primera vez» es desde que se encendió la radio. Es como el pop-up APRS de los Yaesu.

Las normas y la grafía APRS son las mismas que en el DM-32 / WAVE-X+, la app Android y los trackers; el Voice Alert y el timbre de proximidad también están en el DM-32.

## Los cuatro modos analógicos

Los mismos que el DM-32 con WAVE-X+, y con el mismo reparto:

| Modo | Recibe | Emite |
|---|---|---|
| FM (ancha y estrecha) | sí | sí |
| AM | sí | no |
| Banda lateral (LSB, USB) | sí | no |
| Telegrafía (CW A1A) | sí | sí |

- **De 28 MHz arriba** los cuatro van por el BK4819, también la banda lateral y la telegrafía: 10 m, 6 m, 2 m, 70 cm… con la antena de siempre. El chip del DM-32 (FD6818) es de la misma familia y WAVE-X+ los recibe así; aquí se usa su misma receta (ficha [02](drivers/02-bk4819.md)).
- **Por debajo de 28 MHz**, AM, banda lateral y telegrafía van por el receptor de onda corta (SI4732, antena 2). La banda lateral y la telegrafía necesitan ahí su parche, que se carga desde el PC.
- La radio comercial (WFM) es aparte.

### Qué antena hace falta

La radio tiene tres receptores en la placa y dos tomas, y **solo recibe uno a la vez**. El reparto lo fija la placa; el firmware elige solo por la frecuencia y el modo, y cuando hace falta la segunda toma la pantalla dice `ANT 2`:

| Receptor | Toma | Para qué |
|---|---|---|
| BK4819 A | **1, la principal** | VHF, UHF, 6 m y 10 m (de 28 MHz arriba; en FM, desde 18), APRS y banda aérea. También toda la emisión, HF incluida |
| BK4819 B | ninguna | En el esquema V2 su entrada no llega a ninguna antena: no sirve como segundo receptor |
| SI4732 | **2** | Radio FM comercial, y onda larga, media y corta |

No hay conmutador entre las dos tomas: una antena de HF en la 2 no sirve para emitir, y la de VHF / UHF en la 1 no ayuda a la onda corta.

## Telegrafía (CW A1A)

Como en el DM-32 con WAVE-X+: la portadora, manipulada, por la misma antena con la que se escucha.

- **Dónde:** en modo CW, en los tramos de telegrafía del plan de la región. **10 m:** 28,000–28,070 MHz, igual en las tres. **2 m:** 144,000–144,400 en la Región 1 (hasta 144,360 en la 2). **70 cm** (432,000–432,400 en la 1): `TX UNTESTED` hasta medir los armónicos de la radio. **17, 15 y 12 m** (18,068–18,095, 21,000–21,070 y 24,890–24,915 MHz, los tramos comunes a las tres regiones): `TX UNTESTED` hasta medirlos; con fábrica el segundo armónico salía a solo −20 a −26 dBc y **hará falta un filtro paso bajo externo por banda** ([ESPURIAS](normas/ESPURIAS.md)). En las balizas y donde el plan no pone telegrafía, `NO CW HERE`; por debajo de 18 MHz, `NO TX: RADIO` (ahí no empieza el transmisor). En la CB, `CB: RX ONLY` ([CB27](CB27.md)).
- **El manipulador son las dos teclas laterales** (en el simulador, S1 y S2, o `[` y `]` del teclado). En Operación y en CW dejan de hacer su función. La PTT no manipula: avisa de con qué se hace.
- **Keyer:** *Straight* (cualquiera de las dos es el manipulador vertical), *Iambic A* o *Iambic B* (lateral 1 puntos, lateral 2 rayas; *Paddles* las cambia). Es el manipulador de `cwkeyer.c` de WAVE-X+, sin tocar: velocidad de 10 a 30 palabras por minuto, *Weight* (raya de 2,5 a 4,5 puntos) y *Auto space*.
- **Break-in:** el transmisor sigue arriba entre elementos y vuelve a recibir de 0,5 a 2 s después del último (0,8 de fábrica).
- **Sidetone:** se oye lo que sale, con la nota de *CW pitch*. **Practice:** suena y no sale nada.
- Con la TX cerrada no sale ni suena nada, y la pantalla dice `TX LOCKED`. Para probar el manipulador, *Practice*.

| | | | | |
|---|---|---|---|---|
| ![En su tramo](img/operacion_cw.png) | ![Con portadora](img/operacion_cw_tx.png) | ![Práctica](img/operacion_cw_practica.png) | ![Fuera del tramo](img/operacion_cw_fuera.png) | ![En 2 m](img/operacion_cw_2m.png) |

Lo que el firmware pide a la placa está en `mando_manipula()` (`emisora/gui/mando.h`): cada milisegundo, con lo apretado, y devuelve si hay portadora, si se sigue en transmisión sin ella o si se vuelve a recibir. La rampa de 5 ms de cada flanco (coseno alzado en la potencia, para no dar chasquidos) y apagar el amplificador con el manipulador arriba son cosa de la placa: ficha [02](drivers/02-bk4819.md). **Nada de esto está probado en una radio**, y la TX sigue cerrada.

## Región de la IARU

Las bandas y lo que se puede emitir dependen de la región. *RADIO > Region*: **Auto**, 1, 2 o 3.

- **Auto** toma la de la posición (la fija, la del GPS o la última que dio) y, mientras no ha habido ninguna, la del huso horario: de UTC−10 a UTC−3, la 2; de UTC+5 en adelante, la 3; el resto, la 1. Es lo que hace el DM-32. El ajuste enseña cuál ha salido: `Auto: 1`.
- El plan de 2 m y 70 cm es `bandplan.c` de WAVE-X+, **el mismo archivo del DM-32**, y las regiones, su `region.c`. El de 10 m va aparte, en `bandas.c`. Detalle y fuentes: [normas/BANDAS.md](normas/BANDAS.md).
- Cambia: los bordes de 80 m, 40 m, 6 m, 2 m y 70 cm; la onda media (canales de 10 kHz en la Región 2); las bandas que solo hay en una (4 m y PMR en la 1; 1,25 m en la 2); y dónde hay FM, datos y telegrafía.

| | | |
|---|---|---|
| ![146,520 MHz en la Región 1](img/operacion_146_r1.png) | ![La misma en la Región 2](img/operacion_146_r2.png) | ![El ajuste](img/ajustes_radio.png) |

## Ajustes

65 ajustes en doce grupos, todos en orden alfabético, grupos y ajustes (lo comprueban las pruebas):

| Grupo | Ajustes |
|---|---|
| AM | AM filter (banda aérea: ancho, canales de 8,33 kHz, *Factory*: la receta de la 1.16, o *Test*: siete recetas seguidas; las dos, de pruebas), SW filter (onda corta, de 1 a 6 kHz) |
| APRS | baliza, indicativo, formato, corrección de errores (FEC), módem, ruta, símbolo… |
| AUDIO | AGC, Blanker, Noise reduction (Off, NR, NR2), Notch |
| CW | Auto space, Break-in, CW filter (50, 100, 150, 250, 350, 500 Hz), CW offset (±300 Hz), CW pitch (300 a 1000 Hz), Keyer, Paddles, Practice, Sidetone, Speed, Weight |
| DISPLAY | Backlight, Compass, Key light, Theme, Time zone |
| EQUALIZER | Bass, Treble: de −12 a +12 dB, de 3 en 3 |
| FM | ARS; RPT shift, Tone, Width: del canal que se tiene delante |
| KEYS | laterales, alarma y las cuatro de abajo |
| RADIO | Freq trim (±5,0 ppm, del cristal: [CALIBRACION-CRISTAL](CALIBRACION-CRISTAL.md)), Region (Auto, 1, 2, 3), Squelch (0 abierto, hasta 9), Step (desde 10 Hz; el de USB, LSB y CW, aparte) |
| SSB | SSB filter (de 0,5 a 4 kHz) |
| SYSTEM | About, Factory settings |
| WATCH | guardias, MMSI, condado, VOR |

Los de AM, AUDIO, EQUALIZER y SSB, *CW filter* y *CW offset* **se guardan pero aún no se oyen**: dicen qué filtro lleva cada modo ([SONIDO.md](SONIDO.md)), y sonarán cuando el audio pase por el procesador. El resto ya hace algo.

- **Búsqueda:** una pulsación por letra, como en un teléfono. 8-4-3-6 encuentra Theme.
- El valor se ve mientras se elige. OK lo guarda y BACK lo deja como estaba.
- Se guardan con versión y suma de control: si están dañados, se usan los de fábrica. Cómo se escriben: [GUARDADO.md](GUARDADO.md).

## Qué se ha mirado de otros equipos

Manuales de Yaesu FT-5D (avanzado y APRS), FT-270, FT-891 y FTA-850, de Icom IC-M94D, y el de fábrica de la RT-880G. Se toman ideas y nombres corrientes; las pantallas son propias.

| Idea | De dónde | Aquí |
|---|---|---|
| Menú de funciones que se elige con el número | FTA-850 | Menú F |
| SCOPE: barras, cascada, marca, picos, suelo de ruido, memorias de la zona | DM-32 con WAVE-X+ | SCOPE, con las mismas anchuras |
| Ajustes en grupos con nombre, no una lista numerada | FT-5D, FT-891 | Doce grupos. Sin números: cambiarían al añadir otros |
| Nombres: Beacon interval, Digi path, My symbol, SmartBeaconing, RPT shift, Step | FT-5D | Los mismos |
| Mantener la tecla de menú para los ajustes | FT-891 | OK mantenida |
| BACK cambia de A a B, `#` VFO/MR, `*` borra, mantener `*` bloquea | RT-880G de fábrica | Igual |
| Blancos alrededor del barco, alcance elegible, ▲▼ de cerca a lejos y ENT para el detalle | IC-M94D | Mapa |
| MOB: marcar, volver y confirmar para acabar | IC-M94D | MOB |

Alertas, guardia, DSC, balizas, SAME, satélites y VOR: [DECODIFICADORES](DECODIFICADORES.md).

### Ajustes que vendrán, cuando exista su función

| Grupo | Ajustes |
|---|---|
| APRS | filtro por tipo, grupos y boletines, avisos y sonidos, unidades, estado, posición a mano y P1–P10, textos rápidos |
| CONFIG | APO, BCLO, pitido, TOT (siempre activo), ahorro en espera, aviso de batería baja |
| DISPLAY | brillo, tiempo de luz, mensaje de inicio, volver solo a Operación |
| MEMORY | nombre, saltar, escribir |
| SCAN | reanudar, ancho, prioridad |
| MARINE | grupos de canales. AIS y su aviso por CPA y TCPA, solo recepción |
| SIGNALING | tipo de silenciador, DCS, 1750 Hz |

Fuera, por decisión anterior: cifrado de voz, escucha remota y aturdir o matar por DTMF.
