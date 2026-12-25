# Manejo: teclas, menú F y ajustes

Código: [`emisora/gui/mando.c`](../emisora/gui/mando.c). Se prueba en el PC y en el navegador (`make -C emisora web` → `emisora/build/radio.html`). **Sin probar en la radio.**

## Teclas

| Tecla | Corta | Mantenida |
|---|---|---|
| OK | elige o acepta; en Operación, menú F | en Operación y en el menú F, ajustes; en lo demás, menú F |
| BACK | vuelve; en Operación, A/B | a Operación, desde donde sea |
| ▲ ▼ | sintoniza, mueve la lista o cambia el valor | lo mismo, cada vez más deprisa |
| `*` `#` | izquierda y derecha; en Operación, modo y VFO/MR; al escribir, borrar y Aa1 | `*` bloquea y desbloquea; al escribir, borra todo |
| 1 a 4 | cifra | las cuatro teclas de abajo de la pantalla |
| Laterales y alarma | la función elegida en KEYS | la función elegida en KEYS |

- Frecuencia: seis cifras (145500), o con punto (`#`) y OK: 7`#`1 OK = 7,1 MHz. `*` borra.
- Pulsación larga: 600 ms. Dos teclas a la vez no hacen nada. Lo que esté apretado al encender no cuenta.
- La PTT va por otro camino. De momento solo avisa: TX LOCKED.

## Menú F

Cuatro páginas: APRS, RADIO, NAV y SYSTEM. Cada función está en el sitio de su tecla, así que «OK y número» es siempre lo mismo. Mantener el número la pone en una de las cuatro teclas de abajo. Lo que dice SOON aún no está hecho.

- SCOPE está en la cuarta página, en `#`.
- STEP, TONE, OFFSET y SQL abren su ajuste: Step y Squelch en RADIO; Tone y RPT shift en FM.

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

Al sintonizar de 87,5 a 108 MHz (FM, en el menú F), Operación enseña lo que dice el RDS de la emisora: nombre, tipo de programa, texto, código PI, cuántas frecuencias alternativas anuncia y cuántas emisoras de su cadena (EON). Si da avisos de tráfico lo dice, y el panel se pone en rojo mientras hay uno en el aire.

- El nombre solo sale cuando han llegado sus cuatro partes; antes, puntos.
- «% CLEAN»: los grupos RDS que llegan enteros.
- Al cambiar de emisora se empieza de cero.
- El decodificador es el de WAVE-X+ (`rds.c`). Los grupos los dará el SI4732: **sin probar en la radio**. En el simulador hay una emisora inventada en 98,0 MHz.
- Aún no cambia sola a una frecuencia alternativa ni sigue los avisos de tráfico de otra emisora de la cadena.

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

## Ajustes

54 ajustes en doce grupos, todos en orden alfabético, grupos y ajustes (lo comprueban las pruebas):

| Grupo | Ajustes |
|---|---|
| AM | AM filter (banda aérea: ancho o canales de 8,33 kHz), SW filter (onda corta, de 1 a 6 kHz) |
| APRS | baliza, indicativo, formato, ruta, símbolo… |
| AUDIO | AGC, Blanker, Noise reduction (Off, NR, NR2), Notch |
| CW | CW filter (100, 225, 500 Hz), CW pitch (600, 700, 800 Hz) |
| DISPLAY | Compass, Theme, Time zone |
| EQUALIZER | Bass, Treble: de −12 a +12 dB, de 3 en 3 |
| FM | RPT shift, Tone, Width: del canal que se tiene delante |
| KEYS | laterales, alarma y las cuatro de abajo |
| RADIO | Squelch (0 abierto, hasta 9), Step |
| SSB | SSB filter (de 0,5 a 4 kHz) |
| SYSTEM | About, Factory settings |
| WATCH | guardias, MMSI, condado, VOR |

Los de AM, AUDIO, CW, EQUALIZER y SSB, y Squelch, **se guardan pero aún no se oyen**: dicen qué filtro lleva cada modo ([SONIDO.md](SONIDO.md)), y sonarán cuando el audio pase por el procesador. El resto ya hace algo.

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
