# Emisora: lógica y pantallas

C sin nada de la placa. Se prueba y se dibuja en el PC. **Sin probar en la radio.** Operación, brújula, GPS, reloj, baliza, estaciones, mensajes, menú F, ajustes, altitud, mapa, hombre al agua, alertas, guardia, DSC, balizas, SAME, satélites y VOR, aprobadas por Manuel el 2026-12-25; también el panel de VOR.

| Archivo | Qué hace |
|---|---|
| `src/bandas.c` | 23 bandas con sus bordes en las tres regiones de la IARU, qué receptor atiende cada frecuencia y dónde se podría transmitir FM, datos o telegrafía (2 m y 70 cm, con el plan de WAVE-X+) |
| `src/vfo.c` | VFO A y B, memorias, pasos, bandas y teclado |
| `src/smeter.c` | S-meter IARU, la escala de la app |
| `src/baliza.c` | Hora del GPS y balizas APRS ([detalle](../docs/BALIZAS.md)) |
| `src/estaciones.c` | Estaciones y objetos oídos: 24, por hora, distancia o nombre |
| `src/mensajes.c` | Mensajes APRS, acuses y reintentos ([detalle](../docs/MENSAJES.md)) |
| `src/aprs.c` | Reparte lo que entra y ordena lo que sale: acuses, mensajes y baliza |
| `src/editor.c` | Escribir con el teclado numérico |
| `src/teclas.c` | Antirrebote, pulsación larga y repetición |
| `src/ajustes.c` | Los ajustes, su menú y la búsqueda |
| `src/funciones.c` | Lo que se puede poner en una tecla o en el menú F |
| `src/altura.c` | Altitud de los últimos diez minutos |
| `src/rastro.c` | Por dónde hemos ido: 64 puntos, cada vez más separados |
| `src/guarda.c` | Guardar en la flash sin perder lo anterior ([detalle](../docs/GUARDADO.md)) |
| `src/nor.c` | Driver de la flash externa; escribe solo en nuestra zona |
| `src/satelites.c` | Lista de satélites guardada, para los pasos y el Doppler |
| `src/alerta.c` | Cola de alertas: la más grave, delante |
| `src/escucha.c` | Qué se sintoniza y con qué decodificador; la guardia y cuánto escucha de verdad |
| `src/pasos.c` | Próximos pasos de satélites, camino por el cielo y Doppler |
| `src/barrido.c` | SCOPE: barrido punto a punto, picos, suelo de ruido, cascada y marcas de las memorias |
| `src/sonido.c` | Qué filtro lleva cada modo ([detalle](../docs/SONIDO.md)) |
| `src/cw.c` | Telegrafía A1A: cuándo hay portadora, con el manipulador de WAVE-X+ y la pausa de vuelta a recepción |
| `src/modem.c` | El módem del modo APRS: cuál toca en cada frecuencia, la recepción con los decodificadores propios del núcleo (`afsk12`, `afsk300`) y la línea de FSK para emitir |
| `src/enlace.c` | El cable con el [instalador web](../instalador/README.md) |
| `src/faros.c` | Los VOR del mundo en la flash externa: nombre, distancia y radial según el GPS |
| `gui/memoria.c` | Qué se guarda y cuándo |
| `gui/mando.c` | Qué hace cada tecla en cada pantalla ([detalle](../docs/MANEJO.md)) |
| `gui/lienzo.c` | Dibujo por franjas de 8 líneas; solo envía las casillas que cambian |
| `gui/pantalla.c` | Operación, brújula, GPS, reloj y baliza |
| `gui/pantalla_aprs.c` | Estaciones, ficha, mensajes, conversación, escribir y textos rápidos |
| `gui/pantalla_menu.c` | Menú F, ajustes, búsqueda, altitud y acerca de |
| `gui/pantalla_mapa.c` | Mapa |
| `gui/pantalla_socorro.c` | Ventana de alerta, guardia, DSC, balizas, búsqueda y SAME |
| `gui/pantalla_cielo.c` | Satélites, y el panel de VOR de Operación |
| `gui/pantalla_scope.c` | SCOPE |
| `gui/pantalla_fm.c` | Radio comercial: su pantalla y el panel de Operación, con el RDS |

`make test` prueba, `make capturas` dibuja (en `docs/img`), `make tamano` mide lo que ocupa de verdad en el Cortex-M4 (enlazada, sin lo que el enlazador quita, más los drivers del diagnóstico; falla si no cabe en los 251 904 bytes; `LTO=1` con -flto) y `make web` hace una radio que se maneja en el navegador.

Enviar menos a la pantalla es menos ruido en recepción. Pantalla entera: 153 600 bytes. Un segundo de reloj: 1280. Un cambio de señal: 5120. Nada cambia: 0.

**TX BAND** quiere decir que la norma y el equipo lo permiten ahí. No abre la transmisión: eso lo dice **TX LOCKED**, arriba.

Todo esto ocupa 239,4 KB de los 246 KB de flash que deja el cargador (contado con la carpeta de compilación limpia; el plan de bandas de las tres regiones, 2,5 KB, y la telegrafía, 0,7 KB), y 33,3 KB de los 48 KB de RAM (el SCOPE, 3,3 KB: casi todo, su cascada; los módems de APRS del procesador, 7,6 KB: 5,5 del motor de señal débil, que lee el AFSK 1200 y los dos FSK y ocupa 5,5 KB de flash; 0,9 del de 300 bd; y 1,2 de la línea de FSK para emitir). **Quedan 6,6 KB de flash.** La cuenta suma los objetos enteros.

Falta: unir todo esto a la placa (pantalla, teclas, GPS y flash).

Fuentes Barlow Condensed y Share Tech Mono, SIL OFL 1.1 (`tools/fuentes`). Símbolos APRS de [hessu/aprs-symbols](https://github.com/hessu/aprs-symbols) (OH7LZB): los 74 más corrientes, sin logotipos de marcas; licencia de cada uno en `tools/fuentes/COPYRIGHT-simbolos.md`.

| | | |
|---|---|---|
| ![](../docs/img/operacion.png) | ![](../docs/img/operacion_b_hf.png) | ![](../docs/img/brujula.png) |
| ![](../docs/img/gps.png) | ![](../docs/img/reloj.png) | ![](../docs/img/baliza.png) |
| ![](../docs/img/estaciones.png) | ![](../docs/img/ficha_movil.png) | ![](../docs/img/ficha_meteo.png) |
| ![](../docs/img/mensajes.png) | ![](../docs/img/conversacion.png) | ![](../docs/img/escribir.png) |
| ![](../docs/img/menu_f_aprs.png) | ![](../docs/img/ajustes.png) | ![](../docs/img/altitud.png) |
| ![](../docs/img/mapa_cerca.png) | ![](../docs/img/mob.png) | ![](../docs/img/mob_mapa.png) |
| ![](../docs/img/alerta_dsc.png) | ![](../docs/img/dsc_ficha.png) | ![](../docs/img/epirb_ficha.png) |
| ![](../docs/img/guardia.png) | ![](../docs/img/buscar.png) | ![](../docs/img/same.png) |
| ![](../docs/img/satelite_paso.png) | ![](../docs/img/satelite_cielo.png) | ![](../docs/img/vor.png) |
| ![](../docs/img/scope.png) | ![](../docs/img/scope_ref.png) | ![](../docs/img/scope_escala_fija.png) |
| ![](../docs/img/radio_fm.png) | ![](../docs/img/radio_fm_trafico.png) | ![](../docs/img/radio_fm_guardadas.png) |
| ![](../docs/img/ajustes.png) | ![](../docs/img/ajustes_audio.png) | ![](../docs/img/ajustes_fm.png) |
| ![](../docs/img/vor_nada.png) | ![](../docs/img/vor_test.png) | ![](../docs/img/vor_ils.png) |
