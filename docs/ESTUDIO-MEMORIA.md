<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Estudio para liberar RAM y flash

Con el método del [estudio de WAVE-X+](https://github.com/EA7JRS/wavexplus/blob/main/docs/es/ESTUDIO_MEMORIA.md): medir, proponer por fases y probar cada fase en la radio antes de darla por buena. Medido el 1 de enero de 2027 sobre `main` (3323f39) con `arm-none-eabi-size`, `nm -S`, el mapa del enlazador y `gdb ptype/o`.

## 1. Dónde estamos

| Zona | Total | Usado | Libre |
|---|---|---|---|
| RAM del AT32F423 | 48 KB | 36,7 KB fijos + 5,4 KB de la zona por turnos | **6,0 KB, todo pila** |
| Flash interna para la emisora | 246 KB (256 menos los 10 del cargador) | 219,4 KB | **26,6 KB** |
| Flash externa W25Q32, zonas nuestras | 256 KB de 4 MB | símbolos, VOR y lo guardado | sobra |

La pila tiene 6 152 bytes y la emulación usa 1 328 como mucho. No hay PSRAM.

## 2. Quién ocupa la RAM

| Bytes | Qué | Dónde |
|---|---|---|
| 13 192 | `m`, el estado de la emisora | `radio/src/main.c` |
| · 5 988 | APRS: 24 estaciones (2 980), 24 mensajes (2 792), baliza | |
| · 3 280 | SCOPE: cascada de 56 filas y cuatro trazas | `barrido_t` |
| · 864 / 684 / 520 / 328 / 272 / 264 | VFO, alertas, rastro, vista, SAME oídas, pasos | |
| 5 416 | Zona por turnos: APRS 1200, identificación de VOR o SINAD | `radio.ld` |
| 3 840 | Franja de pantalla, 8 líneas de 240 puntos | `lienzo.c` |
| 2 960 + 480 + 320 | Satélites: 10 órbitas SGP4, pasos y nombres | `sats.c` |
| 1 352 + 576 | Decodificador DSC y su lista | `dsc.c` |
| 840 | Lista de radiobalizas de 406 | `b406.c` |
| 771 + 257 + 257 | Decodificador SAME | `same.c` |
| 1 024 | Anillo de audio del ADC | `audio.c` |
| 964 | `r` | `main.c` |
| 844 | Copia de los VFO para guardar | `memoria.c` |
| 720 | Mapa de estaciones | `pantalla_mapa.c` |
| 664 | Cola de dos tramas del módem | `modem.c` |

## 3. Quién ocupa la flash

| KB | Qué |
|---|---|
| 30,4 | Las siete fuentes |
| 17,5 | `mando.c` (solo `mando_tecla`, 6,6) |
| 13,7 | Satélites: SGP4, pasos y la pantalla del cielo; más la aritmética de doble precisión |
| 13,1 | `aprs_fmt.c`: leer y escribir APRS |
| 12,9 / 10,7 / 8,5 / 7,3 | Pantallas: principal, socorro, APRS, menús |
| 10,4 | Ajustes y sus textos |
| 5,8 | Demodulador de señal débil |
| 5,7 | DSC y radiobalizas |
| 5,7 | GPS |
| 3,1 | Declinación magnética (WMM), 1,4 de tabla |
| 2,9 / 2,7 | SCOPE, RDS |
| 1,7 | Solo de pruebas: SINAD de DIAG (las recetas de AM, 0,4, ya no están) |
| 1,6 (3,5 con su pantalla) | SAME, la radio del tiempo de EE. UU. |

## 4. Propuesta por fases

### RAM

| Fase | Qué | Libera | Riesgo | Hay que probar |
|---|---|---|---|---|
| R1 | Pila de 6 a 4 KB, medida antes con una marca en la radio (DIAG dice cuánto se ha usado de verdad) | 2,0 KB | bajo si se mide | todas las pantallas, APRS, satélites |
| R2 | SCOPE a la zona por turnos: barriendo no hay APRS, VOR ni SINAD | 3,3 KB | bajo; la cascada se pierde al salir | SCOPE y vuelta a APRS |
| R3 | Los decodificadores DSC y SAME a la zona por turnos (las listas se quedan) | 2,6 KB | bajo | canal 70, WX |
| R4 | Franja de 8 a 4 líneas | 1,9 KB | pantalla más lenta: medirlo | velocidad de pintado |
| R5 | Satélites: una órbita en RAM (la elegida) y los pasos, uno a uno | 2,6 KB | medio: más cálculo al abrir la lista | lista de pasos, seguimiento |
| R6 | Mensajes: 24 en la flash externa y 8 en RAM | 1,8 KB | medio | mensajería completa |

R1 a R4 dan **9,8 KB**; con R5 y R6, **14,2 KB**. La zona por turnos no crece: SCOPE y DSC caben en sus 5,4 KB. R1 no libera por sí sola: baja el mínimo que exige el enlazador, para poder gastar lo que liberan las demás.

### Flash

| Fase | Qué | Libera | Riesgo | Hay que probar |
|---|---|---|---|---|
| F1 | Fuera lo de pruebas al cerrar la 1.0: SINAD y *Factory* (las recetas de AM ya salieron en la 0.0.6) | 2,1 KB | ninguno | — |
| F2 | Tabla del WMM a la flash externa, con los VOR | 1,4 KB | bajo | declinación |
| F3 | Fuentes de cifras grandes (`num42`, `num28`: 6,2 KB) a la flash externa | 6,2 KB | medio: leer por SPI al pintar | velocidad del dial |
| F4 | Todas las fuentes a la flash externa | 30 KB | alto: sin instalador no hay letras; hace falta una fuente mínima dentro | todo |
| F5 | LTO y revisión de `-Os` por archivo | por medir (en WAVE-X+, 1–2 %) | medio: tiempos del audio | APRS, CW |
| F6 | SAME como opción de compilación (solo sirve en América) | 3,5 KB | decisión | — |
| F7 | Repasar `mando_tecla` y las pantallas de socorro: textos y código repetido | 2–4 KB | bajo | manejo |

F1, F2, F3 y F7 dan **12–14 KB** sin tocar funciones; con F4, más de 40.

## 5. Lo que necesita la 1.0

Sin medir aún: decodificador de CW (en WAVE-X+, unos 3 KB de flash y 1 KB de RAM), CMX868, SI4732 en onda corta con SSB (el parche del chip son 16 KB, que irían a la flash externa), emisión y el micrófono. La RAM es lo primero que falta: por eso el orden propuesto es **R1, R2, R3** y después F1–F3.

## 6. Cómo se hace cada fase

1. Rama y PR por fase, con la medida de antes y después en esta tabla.
2. Pruebas del PC y emulación en verde; la emulación comprueba el margen de pila.
3. Firmware de prueba en la radio y la lista de la columna «Hay que probar», antes de pasar a la siguiente.

| Fase | Versión | Antes | Después | En la radio |
|---|---|---|---|---|
| — | 0.0.5 | RAM libre 6,0 KB (pila); flash libre 26,6 KB | | punto de partida |
| R1 | 0.0.5 | pila mínima exigida 6 KB | 4 KB; la radio dice por el cable lo que ha usado de verdad (`stack 1328 of 11776`, a los 10 s y cada minuto) | **por probar**: anotar el mayor `stack` tras pasar por todas las pantallas |
| R2 | 0.0.5 | SCOPE, 3 280 bytes fijos | en la zona por turnos | sustituida: SCOPE se quitó |
| R3 | 0.0.5 | DSC 1 352 y SAME 1 285 bytes fijos | en la zona por turnos | sin efecto visible: la radio aún no les da audio |
| R1–R3 | 0.0.5 | RAM fija 36,7 KB; libre 6,0 KB | RAM fija **31,2 KB**; libre **11,5 KB** (5,6 KB más); flash libre 26,0 KB | |
| Sin SCOPE | 0.0.6 | flash libre 26,0 KB | flash libre **30,1 KB** (4,1 KB más); RAM, igual | — |
| Estado | 0.0.6 | | RAM libre **11,5 KB**; flash libre **30,2 KB** (sin la prueba de recetas de AM) | APRS decodifica; `stack 1448 of 11792` (2027-01-01) |
| Con el TNC KISS | 0.0.6 | | RAM libre **10,6 KB** (0,9 KB del anillo del cable y una trama); flash libre **29,1 KB** | — |
| Con MDC-1200 | 0.0.6 | | RAM libre **10,3 KB**; flash libre **27,9 KB** | — |
| Con los nombres de MDC-1200 y la pantalla de AllStarLink | 0.0.6 | | RAM libre **10,3 KB**; flash libre **25,8 KB** | — |
| Con los canales de 8,33 kHz (ACARS, probado y retirado: costaba 3,6 KB de flash y 1 KB de RAM) | 0.0.6 | | RAM libre **10,3 KB**; flash libre **24,8 KB** | — |
| Con la hora del RDS | 0.0.6 | | RAM libre **10,3 KB**; flash libre **25,3 KB** | APRS decodifica; `stack 1480 of 10560` (2027-01-01, sin la hora del RDS) |

**Visto al hacerlo:**

- **SCOPE no barría en la radio** (la emisora de la radio no medía punto a punto; solo el simulador). **Manuel decidió quitarlo (2027-01-01)**: fuera la pantalla, el barrido, su tecla del menú F y su parte del manual. Se recupera del historial (hasta el commit 0b8da13) si un día hace falta.
- **F2 (tabla del WMM a la flash externa) cuesta más de lo estimado**: la tabla está en `core/wavexplus/src/wmm_cof.h`, copia sin tocar de WAVE-X+. Hay que cambiarlo primero allí, añadir la tabla al instalador web y a la carga por el cable, y leerla a la pila (1,4 KB) en cada cálculo. Por 1,4 KB de flash conviene dejarlo para cuando la flash apriete; antes dan más F1 y F3.
