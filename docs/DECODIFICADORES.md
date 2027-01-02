# Cómo operan los decodificadores en WAVE-X+, y aquí

Leído en el código de [WAVE-X+](https://github.com/EA7JRS/wavexplus), commit `2c1a9df`, el 2026-12-25. Sirve de base para las pantallas de la RT-880G, hechas y probadas en el PC, **sin probar en la radio**.

## WAVE-X+

| | Dónde escucha | Cuándo | Qué hace al oír algo |
|---|---|---|---|
| **SAME** | el canal NOAA más fuerte de los siete, elegido cada media hora | cada 5 s, 0,4 s; si empieza una cabecera, hasta 20 s | ventana del color del nivel, aviso cada 3 s y se queda oyendo el canal. También salta con el tono de 1050 Hz |
| **EPIRB 406** | 406,031 MHz; con P1 y P2, 406,025 / ,028 / ,037 / ,040 | con su pantalla abierta, o como guardia en VFO B en modo marino | lista por baliza, ficha y GO TO. Ventana solo si es una alerta real, no con autoprueba |
| **121,5 MHz** | AM, con `*` desde la pantalla de EPIRB | a mano | barra de señal con pico, atenuador, pitido según la señal y detector del tono barrido |
| **DSC / LSD** | canal 70, 156,525 MHz; con `0`, onda media y corta: 2187,5, 4207,5, 6312, 8414,5, 12 577 y 16 804,5 kHz | con su pantalla abierta, o como guardia en VFO B (solo el 70) | lista y ficha. Ventana con socorro, urgencia o llamada a tu MMSI (dos). `#` escucha el canal propuesto; con canal automático va solo y vuelve al 70 tras 5 min sin señal. En onda media y corta, en USB 1,7 kHz por debajo y con las dos polaridades a la vez ([abajo](#dsc-de-onda-media-y-corta)) |
| **VOR** | 108–117,975 MHz, AM | en modo aéreo | solo la identificación en Morse; la 2.1.14 **no la lee por debajo de 10 palabras por minuto** ([medida](../core/README.md#identificación)); un VOR va a unas 7. No da el radial |
| **Satélites** | bajada y subida del satélite | al elegirlo | próximos pasos con cuenta atrás, cielo, puntería y Doppler de los dos enlaces; corrige cada 400 Hz y admite ajuste fino |
| **SSDV** | 434,000 MHz, 4800 o 2400 Bd | con su pantalla abierta | dibuja cada paquete al llegar y guarda la última imagen |

Todas las ventanas de alerta son la misma: al cerrarla, esa misma alerta no vuelve en 10 minutos.

## Límites que conviene saber

- **La guardia no es continua.** Hay un solo receptor: el VFO B se mira a ratos, y **solo mientras el A está callado**. Una emisora marina con LSD tiene un receptor aparte siempre en el canal 70.
- **406 MHz en guardia puede perder ráfagas.** Se mira cada 0,18 s más o menos, y la portadora previa de la baliza dura 0,16 s. La baliza repite cada 50 s.
- **Al ir a otro canal desde DSC** se deja el 70 hasta volver.
- **SAME solo existe en EE. UU. y Canadá**, y pocos países más. En España no se emite.
- El MMSI y la posición de una llamada salen de lo que manda el otro equipo: no prueban quién es.

## Aquí

La RT-880G tiene la misma limitación: solo un receptor de VHF y UHF. El SI4732 es de onda corta y FM comercial.

| Pantalla | Cómo se llega | Qué hace |
|---|---|---|
| Alerta | sola | encima de todo, también con el teclado bloqueado. OK la abre, `#` escucha su canal, BACK la cierra; otra tecla solo calla el sonido |
| WATCH | F, 4.ª página, `*` | enciende CH 16, DSC, 406 y SAME, y dice qué parte del tiempo los escucha |
| DSC | F, 4.ª página, 9 | llamadas, ficha, ir a, escuchar el canal; `*` canal automático; `0` canal 70 u onda media y corta |
| EPIRB | F, 4.ª página, 8 | balizas, ficha, ir a, buscar por señal |
| ACARS | F, 3.ª página, 9 | mensajes entre aviones y tierra, los cuatro últimos con su texto; `*` `#` canal |
| SEARCH | `#` en EPIRB | 121,5 o 406 MHz: nivel, último minuto y dónde se oyó más fuerte |
| SAME | F, 4.ª página, 7 | cuatro últimas alertas; `#` pone el condado |
| SAT | F, 3.ª página, 7 | pasos, cielo, puntería y Doppler |
| APRS de 1200 (AFSK) | modo APRS, de 28 MHz arriba, con *APRS > Modem* en AFSK 1200 | el APRS de VHF, por el CMX868 y por el procesador a la vez ([señal débil](pruebas/APRS-SENAL-DEBIL.md)) |
| APRS a 300 bd | solo, en modo APRS por debajo de 28 MHz | estaciones y mensajes de onda corta, a la misma lista. [Solo recibe](MANEJO.md#el-módem-del-modo-aprs) |
| APRS FSK 4800 y 9600 | modo APRS con *APRS > Modem* en FSK 4800 o FSK 9600 | los trackers APRS LoRa+ en UHF (y, a 9600, cualquier G3RUH), a la misma lista. Con el motor de [señal débil](pruebas/APRS-SENAL-DEBIL.md#fsk-de-9600-y-4800) |
| VOR | sola, al sintonizar de 108 a 117,975 MHz | indicativo y radial en Operación (en la radio, desde la 0.0.5, **solo el indicativo**: el audio de 10 kHz que pide el radial no llega al procesador). Con [los datos en la flash](GUARDADO.md#los-vor-del-mundo), también nombre, distancia y radial según el GPS. En las frecuencias de ILS, solo el indicativo |
| Baliza IBP | sola, al sintonizar 14.100, 18.110, 21.150, 24.930 o 28.200 MHz | qué baliza NCDXF / IARU suena según la hora del GPS: indicativo, locator, distancia y rumbo, segundos que le quedan y la siguiente ([abajo](#balizas-ibp)) |
| FM RADIO | F, 2.ª página, `*` | radio comercial con RDS: [MANEJO](MANEJO.md#radio-comercial) |

### Qué mejora respecto a WAVE-X+

- **La guardia no promete de más.** Mide el tiempo que escucha de verdad y pone WATCH PAUSED cuando el canal principal la tapa, también en Operación.
- **Las alertas se ordenan por gravedad** y no se mezclan: «1 OF 2». Una nueva no quita de delante a otra igual de grave.
- **0,7 s sin hacer caso a las teclas** al aparecer: la pulsación que iba de camino no la cierra. Lo que se estaba escribiendo no se pierde.
- **Socorro acusado:** la ficha dice si se ha oído a alguien acusar recibo, y quién.
- **La elección sigue a la llamada, a la baliza o al satélite**, no a la fila. Así no se borra otra por error cuando entra una nueva.
- **Al buscar, guarda dónde se oyó más fuerte** y señala hacia allí. Un minuto de historia, para girar despacio y ver el hueco.
- **En el mapa**, buques y balizas en apuros.
- **Al salir de una pantalla se vuelve solo a lo que se tenía sintonizado.** No hay nada que restaurar: lo decide la pantalla abierta.
- **VOR con radial**, si el audio lo permite.

### Falta

- La sintonía real: `mando_sintonia()` dice frecuencia, modo y decodificador; el firmware tiene que obedecerla. Los tiempos de la guardia son los de WAVE-X+ y hay que medirlos aquí.
- El aviso de un paso de satélite y el tono de 1050 Hz de NOAA.
- Cargar los satélites desde el ordenador.

## DSC de onda media y corta

`core/src/dschf.c`, propio. ITU-R M.493: 100 baudios y 170 Hz entre los dos tonos, en BLU. El SI4732 escucha en USB 1,7 kHz por debajo de la frecuencia (el centro de los tonos cae en 1700 Hz del audio). La norma pone el estado B (el 0) en el tono alto; el decodificador escucha además con los tonos al revés, para una emisora o una grabación en LSB: la llamada solo cuadra con la buena, y si llegan las dos se da una vez. Las llamadas van a la misma lista y la misma ventana que las del canal 70. El canal automático no salta a VHF mientras se escucha onda corta.

Comprobado con llamadas hechas a propósito (con ruido, al revés, con el emisor a ±100 ppm) y con tres grabaciones reales de sigidwiki (llamadas individuales de seguridad: una prueba de un barco de Malta, el acuse de una prueba de una costera danesa, que estaba grabado al revés, y un barco de Belice que propone pasar a voz en 12 360 kHz). Las grabaciones no van al repositorio; `DSCHF_GRAB=carpeta make -C core dschf` las lee si se tienen. Cuesta 2,6 KB de flash y 3,1 KB de RAM. Como el resto, depende de que el audio llegue al procesador (prueba de PA5). **Necesita el parche de SSB del SI4732**, que no va con el firmware y carga el usuario desde el PC ([ficha 04](drivers/04-si4732.md)): sin él, la USB sale como «parche no instalado» y en onda corta no se oye nada que decodificar.

Otra grabación aportada por Manuel (2027-01-01) trae una llamada y su acuse: la costera 005030001 (Australia) propone a la 002320001 (Reino Unido) pasar a voz en 8291 kHz, y esta acepta. Salen las dos, sin errores. Medido con las cuatro, añadiendo ruido: a −3 dB de señal a ruido en 4 kHz salen todas; a −6 dB, entre 4 y 10 de cada 10; a −9 dB, solo las de la grabación nueva (14 de 20). El centro de los tonos puede ir hasta 40 Hz fuera de sitio.

`dsc_mode(1)` de `core/wavexplus/src/dsc.c` tuvo los tonos cambiados hasta el 2027-01-02 (WAVE-X+, PR 278). Aquí no se usa: este decodificador lee además las grabaciones invertidas.

Todo es solo recepción: no se responde a ninguna llamada DSC. **Ninguna de estas funciones sustituye a un equipo de socorro.**

## Comprobado con grabaciones reales (2027-01-02)

Audios aportados por Manuel (mp3, pasados a 8000 muestras/s), leídos en el PC con el código de la radio. No van al repositorio.

| Grabación | Decodificador | Resultado |
|---|---|---|
| POCSAG de 1200 Bd (WAVE-X+; aquí no hay buscapersonas) | `pocsag.c` | 12 mensajes reales de Nueva Zelanda |
| Canal de control P25 (WAVE-X+) | `p25.c` | 1624 bloques, 2 malos: red BEE00, sistema 1AE |
| ATIS de navegación interior, 1200 Bd, 1300/2100 Hz | demodulador de DSC del canal 70 | las cinco ráfagas enteras cuadran: 9244095162 (PI5162) tres veces y 9244064041 (PF4041) dos. La radio no las enseña: el ATIS no es una llamada DSC |
| EAS, aviso de tornado (dos) | SAME | cabecera y fin de mensaje en las dos: WXR TOR, KILX/NWS, 2 zonas, 45 min |
| Packet de 300 Bd, 195 s | AFSK 300 | 89 tramas, todas limpias, con el texto seguido |
| ILS, con sus tonos de 90 y 150 Hz | identificación en Morse | ISJC, repitiendo la grabación (trae una pasada) |
| CW, 30 palabras por minuto | CW | `TEST HA8A HA8A`, con algún espacio comido |
| DTMF | DTMF | 179 cifras; sin lista con que compararlas |
| Radiobaliza de 121,5 MHz | tono de socorro | lo reconoce desde el principio hasta el final |

**El tono de socorro saltaba con voz** (también con CW, llamadas de 5 tonos y packet): el detector (`elt_block()` de `analog.c`, copia de WAVE-X+) solo contaba las bajadas de la frecuencia. Corregido en WAVE-X+ 2.1.51 y copiado aquí el 2027-01-02: ahora mira la forma del barrido y su ritmo durante un segundo. Con las 21 grabaciones, solo salta con la radiobaliza; con ruido la sigue viendo hasta 3 dB de señal a ruido.

## ACARS

`core/src/acars.c`, propio (la idea del demodulador, de acarsdec de Thierry Leconte, escrito de nuevo). ARINC 618: MSK de 2400 baudios, tonos de 1200 y 2400 Hz, en AM. Un oscilador de 1800 Hz enganchado a la señal hace de portadora y de reloj. Van dos lectores a medio bit uno del otro: con el tono seguido que precede a cada bloque, uno solo se queda mal colocado la mitad de las veces. Paridad impar por letra y CRC de 16 bits; con una o dos letras tocadas, se arregla.

Comprobado con bloques hechos a propósito (200 seguidos de 200 con ruido y el reloj hasta un 0,15 % fuera; 28 de 30 con la señal 3 dB sobre el ruido en 6 kHz) y con una grabación real: los 14 bloques, de un vuelo de Air New Zealand y su estación de tierra. Cuesta 3,6 KB de flash y 1 KB de RAM. Sin probar en la radio: depende de que la AM entregue el audio sin recortar los 2400 Hz.

**No hechos, y por qué** (leídos en el PC con las grabaciones del 2 de enero):
- **ALE-400** (8 tonos, 50 baudios, onda corta de aficionado): decodificado en el PC (una llamada de MUNICH a BERLIN). Se integrará cuando el SI4732 reciba onda corta en banda lateral.
- **AMSAT P3** (BPSK de 400 bit/s): decodificado en el PC («HI, THIS IS AMSAT P3-D», 1999). Hoy solo lo emite la baliza de QO-100, en 10 489,750 MHz: hace falta un LNB, y su deriva es mayor que lo que tolera el decodificador.
- **Boya de 29,525 MHz**: FSK de 152 Hz a 81,92 baudios, la velocidad de las boyas de oleaje Datawell. Sin su especificación no se ha podido dar con la trama.

## Balizas IBP
## Balizas IBP

`core/wavexplus/src/ibp.c`, copia de WAVE-X+: la tabla de las 18 balizas del International Beacon Project (NCDXF / IARU) y su horario, el mismo que la app APRS LoRa+. Cada baliza emite 10 s por banda (su indicativo en CW a 22 ppm y cuatro rayas de 100 W, 10 W, 1 W y 100 mW), empieza en 14.100 y sube una banda cada 10 s; el ciclo, de 3 minutos, va alineado con las 00:00 UTC.

Al sintonizar una de las cinco frecuencias, en Operación sale la tarjeta en lugar de la fila de modos, como la del VOR: la esfera con la flecha hacia la baliza, el indicativo, su locator, la distancia y el rumbo desde el GPS, los segundos que le quedan y la siguiente. Qué baliza suena lo dice el reloj, no el Morse: hace falta la hora del GPS (sin ella, *NO GPS TIME*). Las rayas que se oigan dicen cómo está la propagación. La tabla es la de [NCDXF](https://www.ncdxf.org/beacon/beaconlocations.html), que no da coordenadas: la posición es el centro del locator. Solo recepción.

<img src="img/operacion_ibp.png" width="240" alt="Baliza IBP en 20 m">
