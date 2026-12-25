# Qué filtro lleva cada modo

Código: `emisora/src/sonido.c` (la tabla) y `core/src/ecual.c` (graves y agudos). Probado en el PC. **Nada de esto suena todavía en la radio**: depende de que el audio llegue al procesador ([núcleo](../core/README.md)).

| Modo | Filtro | AGC | Blanker, reducción de ruido, muesca | Graves y agudos |
|---|---|---|---|---|
| FM | ninguno más: el del propio receptor | no (lo hace el demodulador) | sí | sí |
| AM, banda aérea | paso alto de 300 Hz; con *AM filter* en 8.33 kHz, de 300 a 2500 Hz entre 117,975 y 137 MHz | según *AGC* | sí | sí |
| AM, onda corta | el del SI4732, según *SW filter*: 1 · 1,8 · 2 · 2,5 · 3 · 4 · 6 kHz | según *AGC* | sí | sí |
| LSB, USB | el del SI4732, según *SSB filter*: 0,5 · 1 · 1,2 · 2,2 · 3 · 4 kHz; después, de 300 a 2700 Hz | según *AGC* | sí | sí |
| CW | alrededor de la nota: 100, 225 o 500 Hz, con la nota en 600, 700 u 800 Hz | según *AGC* | sí | sí |
| APRS y datos | nada: al decodificador llega el audio sin tocar | — | — | — |
| FM comercial | nada: no pasa por el procesador | — | — | — |

De fábrica: todo apagado y plano, CW de 225 Hz en 700 Hz, onda corta de 2 kHz, SSB de 3 kHz.

## Ecualizador

Dos mandos, de −12 a +12 dB de 3 en 3: graves con el codo en 250 Hz y agudos con el codo en 2 kHz. Bajar deshace justo lo que hace subir. En plano no cambia ni una muestra, y lo que no cabe se recorta. Ocupa 0,4 KB.

| | 100 Hz | 300 Hz | 1 kHz | 2,5 kHz | 3,5 kHz |
|---|---|---|---|---|---|
| Graves +12 dB | +11,4 | +8,5 | +2,5 | +0,3 | 0,0 |
| Agudos +12 dB | +0,1 | +0,8 | +5,0 | +10,5 | +11,8 |

## Sin comprobar

- Los números que pide el SI4732 para cada ancho (propiedad `0x3102` en AM y el ancho de audio del parche de SSB) están puestos **de memoria**, según la librería de PU2CLR: hay que contrastarlos con la AN332 antes de usarlos.
- Los filtros de CW de WAVE-X+ tienen ya más anchos y notas (de 50 a 500 Hz, de 300 a 1000 Hz) que la copia que hay aquí. Al traer esa versión, el menú los tendrá.
- El silenciador (*Squelch*, 0 a 9): los umbrales de cada nivel salen de la calibración de fábrica del equipo.
