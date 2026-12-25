# Cómo operan los decodificadores en WAVE-X+, y aquí

Leído en el código de [WAVE-X+](https://github.com/EA7JRS/wavexplus), commit `2c1a9df`, el 2026-12-25. Sirve de base para las pantallas de la RT-880G, que **aún no están hechas**.

## WAVE-X+

| | Dónde escucha | Cuándo | Qué hace al oír algo |
|---|---|---|---|
| **SAME** | el canal NOAA más fuerte de los siete, elegido cada media hora | cada 5 s, 0,4 s; si empieza una cabecera, hasta 20 s | ventana del color del nivel, aviso cada 3 s y se queda oyendo el canal. También salta con el tono de 1050 Hz |
| **EPIRB 406** | 406,031 MHz; con P1 y P2, 406,025 / ,028 / ,037 / ,040 | con su pantalla abierta, o como guardia en VFO B en modo marino | lista por baliza, ficha y GO TO. Ventana solo si es una alerta real, no con autoprueba |
| **121,5 MHz** | AM, con `*` desde la pantalla de EPIRB | a mano | barra de señal con pico, atenuador, pitido según la señal y detector del tono barrido |
| **DSC / LSD** | canal 70, 156,525 MHz | con su pantalla abierta, o como guardia en VFO B | lista y ficha. Ventana con socorro, urgencia o llamada a tu MMSI (dos). `#` escucha el canal propuesto; con canal automático va solo y vuelve al 70 tras 5 min sin señal |
| **VOR** | 108–117,975 MHz, AM | en modo aéreo | solo la identificación en Morse. **No da el radial** |
| **Satélites** | bajada y subida del satélite | al elegirlo | próximos pasos con cuenta atrás, cielo, puntería y Doppler de los dos enlaces; corrige cada 400 Hz y admite ajuste fino |
| **SSDV** | 434,000 MHz, 4800 o 2400 Bd | con su pantalla abierta | dibuja cada paquete al llegar y guarda la última imagen |

Todas las ventanas de alerta son la misma: al cerrarla, esa misma alerta no vuelve en 10 minutos.

## Límites que conviene saber

- **La guardia no es continua.** Hay un solo receptor: el VFO B se mira a ratos, y **solo mientras el A está callado**. Una emisora marina con LSD tiene un receptor aparte siempre en el canal 70.
- **406 MHz en guardia puede perder ráfagas.** Se mira cada 0,18 s más o menos, y la portadora previa de la baliza dura 0,16 s. La baliza repite cada 50 s.
- **Al ir a otro canal desde DSC** se deja el 70 hasta volver.
- **SAME solo existe en EE. UU. y Canadá**, y pocos países más. En España no se emite.
- El MMSI y la posición de una llamada salen de lo que manda el otro equipo: no prueban quién es.

## Qué haremos aquí

La RT-880G tiene la misma limitación: solo un receptor de VHF y UHF. El SI4732 es de onda corta y FM comercial.

| Pantalla | De WAVE-X+ | Cambio |
|---|---|---|
| Alertas | una ventana común y 10 minutos sin repetir | encima de cualquier pantalla, también con el teclado bloqueado |
| EPIRB | lista, ficha, GO TO y 121,5 | la elección sigue a la baliza, no a la fila, cuando entra otra. En el mapa |
| DSC | lista, ficha, dos MMSI, canal propuesto | el canal automático, apagado de fábrica. En el mapa |
| Guardia | VFO B | la pantalla dirá «en guardia» solo cuando de verdad esté escuchando, y «A ocupado» cuando no |
| SAME | todo | apagado de fábrica fuera de América |
| VOR | identificación | el radial, si el audio lo permite, y su diferencia con el GPS |
| Satélites | todo | igual, con la brújula que ya hay |

Todo es solo recepción: no se responde a ninguna llamada DSC. **Ninguna de estas funciones sustituye a un equipo de socorro.**
