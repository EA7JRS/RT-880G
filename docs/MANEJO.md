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

## Ajustes

42 ajustes en seis grupos, todos en orden alfabético: APRS, DISPLAY, KEYS, SYSTEM, TX/RX y WATCH. Solo están los que ya hacen algo.

- **Búsqueda:** una pulsación por letra, como en un teléfono. 8-4-3-6 encuentra Theme.
- El valor se ve mientras se elige. OK lo guarda y BACK lo deja como estaba.
- Se guardan con versión y suma de control: si están dañados, se usan los de fábrica. Cómo se escriben: [GUARDADO.md](GUARDADO.md).

## Qué se ha mirado de otros equipos

Manuales de Yaesu FT-5D (avanzado y APRS), FT-270, FT-891 y FTA-850, de Icom IC-M94D, y el de fábrica de la RT-880G. Se toman ideas y nombres corrientes; las pantallas son propias.

| Idea | De dónde | Aquí |
|---|---|---|
| Menú de funciones que se elige con el número | FTA-850 | Menú F |
| Ajustes en grupos con nombre, no una lista numerada | FT-5D, FT-891 | Seis grupos. Sin números: cambiarían al añadir otros |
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
