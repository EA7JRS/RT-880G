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

La cuarta tecla de abajo es COMPASS hasta que haya mapa; entonces será MAP, como en la app.

## Ajustes

33 ajustes en cinco grupos, todos en orden alfabético: APRS, DISPLAY, KEYS, SYSTEM y TX/RX. Solo están los que ya hacen algo.

- **Búsqueda:** una pulsación por letra, como en un teléfono. 8-4-3-6 encuentra Theme.
- El valor se ve mientras se elige. OK lo guarda y BACK lo deja como estaba.
- Se guardan con versión y suma de control: si están dañados, se usan los de fábrica. Falta escribirlos en la flash.

## Qué se ha mirado de otros equipos

Manuales de Yaesu FT-5D (avanzado y APRS), FT-270, FT-891 y FTA-850, y el de fábrica de la RT-880G. Se toman ideas y nombres corrientes; las pantallas son propias.

| Idea | De dónde | Aquí |
|---|---|---|
| Menú de funciones que se elige con el número | FTA-850 | Menú F |
| Ajustes en grupos con nombre, no una lista numerada | FT-5D, FT-891 | Cinco grupos. Sin números: cambiarían al añadir otros |
| Nombres: Beacon interval, Digi path, My symbol, SmartBeaconing, RPT shift, Step | FT-5D | Los mismos |
| Mantener la tecla de menú para los ajustes | FT-891 | OK mantenida |
| BACK cambia de A a B, `#` VFO/MR, `*` borra, mantener `*` bloquea | RT-880G de fábrica | Igual |

### Ajustes que vendrán, cuando exista su función

| Grupo | Ajustes |
|---|---|
| APRS | filtro por tipo, grupos y boletines, avisos y sonidos, unidades, estado, posición a mano y P1–P10, textos rápidos |
| CONFIG | APO, BCLO, pitido, TOT (siempre activo), ahorro en espera |
| DISPLAY | brillo, tiempo de luz, mensaje de inicio |
| MEMORY | nombre, saltar, escribir |
| SCAN | reanudar, ancho, prioridad |
| SIGNALING | tipo de silenciador, DCS, 1750 Hz |

Fuera, por decisión anterior: cifrado de voz, escucha remota y aturdir o matar por DTMF.
