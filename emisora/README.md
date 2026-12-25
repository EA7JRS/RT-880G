# Emisora: lógica y pantallas

C sin nada de la placa. Se prueba y se dibuja en el PC. **Sin probar en la radio.** Pantallas aprobadas por Manuel el 2026-12-25.

| Archivo | Qué hace |
|---|---|
| `src/bandas.c` | 21 bandas, qué receptor atiende cada frecuencia y dónde se podría transmitir |
| `src/vfo.c` | VFO A y B, memorias, pasos, bandas y teclado |
| `src/smeter.c` | S-meter IARU, la escala de la app |
| `src/baliza.c` | Hora del GPS y balizas APRS ([detalle](../docs/BALIZAS.md)) |
| `gui/lienzo.c` | Dibujo por franjas de 8 líneas; solo envía las casillas que cambian |
| `gui/pantalla.c` | Operación, brújula, GPS, reloj y baliza |

`make test` prueba, `make capturas` dibuja (en `docs/img`), `make tamano` mide para el Cortex-M4.

Enviar menos a la pantalla es menos ruido en recepción. Pantalla entera: 153 600 bytes. Un segundo de reloj: 1280. Un cambio de señal: 5120. Nada cambia: 0.

**TX BAND** quiere decir que la norma y el equipo lo permiten ahí. No abre la transmisión: eso lo dice **TX LOCKED**, arriba.

Falta: altitud, mensajes, lista de estaciones, mapa, menú F y tocar las teclas de la radio.

Fuentes Barlow Condensed y Share Tech Mono, SIL OFL 1.1 (`tools/fuentes`).

| | | |
|---|---|---|
| ![](../docs/img/operacion.png) | ![](../docs/img/operacion_b_hf.png) | ![](../docs/img/brujula.png) |
| ![](../docs/img/gps.png) | ![](../docs/img/reloj.png) | ![](../docs/img/baliza.png) |
