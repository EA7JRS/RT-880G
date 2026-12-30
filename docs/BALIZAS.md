# Hora del GPS y balizas APRS

Código: [`emisora/src/baliza.c`](../emisora/src/baliza.c). Probado en el PC, **sin probar en la radio**. La TX está cerrada: la baliza calcula y enseña todo, pero no emite.

## La hora
- Solo vale para las balizas la hora que da el GPS. La de otra fuente (APRS, a mano, RDS) se enseña en el reloj, pero no marca tramas.
- Sin GPS se cuenta con el oscilador interno, que puede irse hasta un 2,5 %: 25 ms por segundo. Se admite un error de 2 s, es decir, **80 s sin GPS**. Pasado ese tiempo, el reloj se pone ámbar, la trama sale sin marca de hora y los turnos esperan.
- Marca `HHMMSSh` (UTC), con `@` si se admiten mensajes. Mic-E no la lleva: su formato no tiene sitio.

## Cuándo sale
| Modo | Regla |
|---|---|
| OFF | Solo a mano |
| FIXED | Cada N minutos, sorteado entre el 80 y el 100 % |
| SMART | SmartBeaconing: ritmo según la velocidad, y al girar |
| SLOT | Siempre al mismo segundo de la hora UTC. El turno sale del indicativo y el SSID, o se elige |

- La primera posición buena tras encender sale en el momento (FIXED y SMART). SLOT espera a su turno.
- Con canal ocupado, otro intento a los 5 s. Nunca dos automáticas en menos de 10 s.
- Sin posición actual, o con HDOP malo, no sale: nunca con una posición vieja.
- Si el GPS atrasa el reloj justo tras un turno, no se repite.
- El destino es `APZ880`, del bloque experimental. Falta registrar uno propio.
- Con **Voice Alert** activo, la baliza sale con el subtono CTCSS de la región (136,5 Hz en la 1, 100,0 en la 2, el elegido en la 3) para que a los demás con Voice Alert se les abra el altavoz: están en alcance simplex de voz. El aviso de recepción y el ajuste se cuentan en [MANEJO](MANEJO.md#avisos-de-lo-que-se-oye). Igual que en el DM-32 / WAVE-X+.

## Comparación con los demás

| | RT-880G | WAVE-X+ | Tracker | iGate | aprx | Dire Wolf |
|---|---|---|---|---|---|---|
| Intervalo fijo | sorteado 80–100 % | fijo | fijo | minuto fijo, por hora o día | sorteado 80–100 % | fijo |
| Turnos UTC | sí, automático o elegido | no | no | no | no | `SLOT=`, a mano |
| SmartBeaconing | sí | sí | sí, con giroscopio | no aplica | no | sí |
| Pendiente de giro | grados por mph | grados por mph (enteras) | **grados por km/h** | — | — | grados por mph |
| Marca de hora | `HHMMSSh` si la hora vale | — | — | `HHMMSSh` | `HHMMSSh` (`timefix`) | — |

La tabla es de las versiones miradas, antes de las correcciones de abajo. Una raya: no lo tiene o no se ha revisado. Versiones miradas: Dire Wolf eda1383, aprx fd075bb (copia de EA7JRS) y WAVE-X+ 9637c6f.

- **Dire Wolf**: `make -C emisora direwolf DW=<clon>` pasa por su función y por la nuestra 972 combinaciones de perfil y velocidad. Diferencia máxima: 1 s en el intervalo y 1° en el giro.
- **Pendiente de giro**: HamHUD y Dire Wolf la dan en grados por mph. El tracker y la app la dividían entre km/h y balizaban con giros menores: a 50 km/h y pendiente 240, 4,8° añadidos en vez de 7,7°. Corrección en [APRS-LoRa-Plus #30](https://github.com/EA7JRS/APRS-LoRa-Plus/pull/30) y [APRS-LoRa-Plus-Android #22](https://github.com/EA7JRS/APRS-LoRa-Plus-Android/pull/22).
- **WAVE-X+** redondeaba a mph enteras. Andando a 3 km/h pedía 90° de giro donde la fórmula da 62°. Corrección en [wavexplus #167](https://github.com/EA7JRS/wavexplus/pull/167).

## Por contrastar
- Los segmentos de FM de 10 m de la Región 1 (29,100–29,300 y 29,520–29,700 MHz) están puestos de memoria, y los de la Región 2 salen de su plan de 2008: comprobar con los planes vigentes ([normas/BANDAS.md](normas/BANDAS.md)).
- El nivel en dBm necesita la calibración de cada radio.
