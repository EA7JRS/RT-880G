# La emisora en la RT-880G

`emisora/` (la lógica y las pantallas, probadas en el PC y en el navegador) con los drivers de `diag/` y una capa de placa
(`src/placa.c`). `make` deja `build/rt880g-radio.bin`, la imagen completa de 246 bloques que espera el cargador de Radtel.

## Primera versión: solo recepción

| Qué | Cómo |
|---|---|
| Reloj | **120 MHz** con el PLL desde el HICK (`src/reloj.c`; sin cristal externo, como la 1.16). Si el PLL no arranca, sigue a 8 MHz y lo dice por el cable |
| Pantalla | ST7789 vertical, 240 × 320, RGB; solo se envían las casillas que cambian. SCK y MOSI directos al registro |
| Teclado | la matriz y las dos laterales, confirmadas con la orden `K` del diagnóstico: MENU es la verde, EXIT la naranja. Se lee cada 10 ms también mientras se pinta la pantalla, y las pulsaciones se aplican al terminar |
| Receptor | BK4819 A en FM (también el modo APRS), por las rutas de fábrica; RSSI y silenciador cada 100 ms |
| Altavoz | solo con el silenciador abierto: ruido < 40 y glitch < 60, lo medido en la radio |
| GPS | 9600 bd, al decodificador de la emisora |
| Batería | fórmula de fábrica, de 6,8 a 8,4 V |
| Flash externa | **solo lectura**: `nor_inicio(…, 0)`, `memoria_tic(…, 0)`, y además la placa corta cualquier orden que no sea leer (`policy_nor`) |
| **Emisión** | **ninguna**. La PTT solo avisa. Lo que la emisora quisiera emitir se descarta, y `policy.c` del diagnóstico no deja abrir las puertas de TX ni escribir los registros de emisión del BK4819 |

Sin AM, SSB ni CW por ahora (el altavoz se calla en esos modos), sin radio comercial (SI4732), sin enlace con el PC, y
los ajustes no se guardan.

## Pruebas

Lo probado en la radio, en [COMPROBACIONES](../docs/COMPROBACIONES.md).

`test/emu_radio.py` arranca la imagen real en el Cortex-M4 emulado del diagnóstico (`diag/test/emu.py`), con sus mismos
chips simulados y sus reglas (falla si algo pudiera transmitir o escribir la flash). Comprueba que la pantalla se dibuja
entera con `0x36` = `0x00`, guarda la pantalla en PPM y mide la pila que queda. Además:

- el PLL pasa a 120 MHz con 3 ciclos de espera de la flash, y nunca por encima de 120 MHz con la LDO en 1,2 V;
- la primera pantalla llega antes de 30 millones de instrucciones (a 8 MHz serían ~4 s: el perro guardián salta a los ~6,5 s);
- ARRIBA mantenida llega a `mando_tecla()`.

## Qué dice por el cable

Al arrancar escribe su versión y el reloj (`reloj 120 MHz (PLL)`, o `reloj 8 MHz` si el PLL no arranca). No contesta a
las órdenes del diagnóstico. Para verlo, escuchar con la radio apagada y encenderla:

```
py tools\rt880_diag.py escucha COM3
```

Mientras recibe, una línea por segundo:

```
rx 145500 kHz  dBm -83  ruido 75  glitch 110  sql 4  cerrado
```

Con ella se ajustan las tablas del silenciador (`sq_ruido`, `sq_glitch` y `sq_dbm` de `src/placa.c`).

## Cargar y volver

```
py tools\rt880_carga.py cargar COM3 rt880g-radio.bin --sin-firma
py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin
```
