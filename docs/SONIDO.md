# Qué filtro lleva cada modo

Código: `emisora/src/sonido.c` (la tabla) y `core/src/ecual.c` (graves y agudos). Probado en el PC. **Nada de esto suena todavía en la radio**: depende de que el audio llegue al procesador ([núcleo](../core/README.md)).

| Modo | Filtro | AGC | Blanker, reducción de ruido, muesca | Graves y agudos |
|---|---|---|---|---|
| FM | ninguno más: el del propio receptor | no (lo hace el demodulador) | sí | sí |
| AM, banda aérea | paso alto de 300 Hz; con *AM filter* en 8.33 kHz, de 300 a 2500 Hz entre 117,975 y 137 MHz | según *AGC* | sí | sí |
| AM, onda corta | el del SI4732, según *SW filter*: 1 · 1,8 · 2 · 2,5 · 3 · 4 · 6 kHz | según *AGC* | sí | sí |
| LSB, USB | el del SI4732, según *SSB filter*: 0,5 · 1 · 1,2 · 2,2 · 3 · 4 kHz; después, de 300 a 2700 Hz | según *AGC* | sí | sí |
| CW | alrededor de la nota: 50, 100, 150, 250, 350 o 500 Hz, con la nota de 300 a 1000 Hz de 50 en 50 | según *AGC* | sí | sí |
| APRS y datos | nada: al decodificador llega el audio sin tocar | — | — | — |
| FM comercial | nada: no pasa por el procesador | — | — | — |

De fábrica: todo apagado y plano, CW de 250 Hz en 700 Hz, onda corta de 2 kHz, SSB de 3 kHz.

## Ecualizador

Dos mandos, de −12 a +12 dB de 3 en 3: graves con el codo en 250 Hz y agudos con el codo en 2 kHz. Bajar deshace justo lo que hace subir. En plano no cambia ni una muestra, y lo que no cabe se recorta. Ocupa 0,4 KB.

| | 100 Hz | 300 Hz | 1 kHz | 2,5 kHz | 3,5 kHz |
|---|---|---|---|---|---|
| Graves +12 dB | +11,4 | +8,5 | +2,5 | +0,3 | 0,0 |
| Agudos +12 dB | +0,1 | +0,8 | +5,0 | +10,5 | +11,8 |

## CW

Los filtros y las notas son los de WAVE-X+ 2.1.25 (`adsp.c`): dos filtros paso-banda en cascada a 8 kHz. Hasta el 2026-12-26 la tabla de `sonido.c` seguía con la numeración antigua de WAVE-X+ (3 anchos y 3 notas) y lo elegido no era lo que se aplicaba: *100 Hz* daba 50, *500 Hz* daba 100, la nota de 600 Hz salía en 300 y la de 800 en 350. Las pruebas comprueban ahora cada combinación: la nota cae en el centro del filtro y, a 700 Hz, el ancho a −3 dB es el que dice el menú (medido: 49, 96, 143, 237, 330 y 469 Hz).

- **El ancho crece con la nota.** WAVE-X+ calcula cada filtro con el mismo Q para todas las notas (Q = 450 / ancho), así que el ancho solo es el del menú a 700 Hz: a 300 Hz, *250 Hz* mide 106 Hz; a 1000 Hz, 320 Hz. El arreglo va en WAVE-X+ (regenerar la tabla con Q = nota × 450 / (700 × ancho)) y se trae con `core/sincronizar.sh`.
- **CW offset** (±300 Hz, de 50 en 50): corre la nota recibida para que caiga en el filtro, como en WAVE-X+. Lo aplicará el driver del receptor junto con la nota (`sonido_t.cw_nota` y `cw_desp`); con la radio sin unir, todavía no hace nada.
- El tono local suena en la nota de *CW pitch*.

## Sin comprobar

- Los anchos de AM en onda corta (propiedad `0x3102` del SI4732) **coinciden con la AN332** (0 = 6 kHz, 1 = 4, 2 = 3, 3 = 2, 4 = 1, 5 = 1,8, 6 = 2,5 kHz). El ancho de audio del parche de SSB **no** está en la AN332 (el parche es de Skyworks, aparte): sigue puesto de memoria, según la librería de PU2CLR.
- El silenciador (*Squelch*, 0 a 9): los umbrales de cada nivel salen de la calibración de fábrica del equipo.
