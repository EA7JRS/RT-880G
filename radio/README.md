# La emisora en la RT-880G

`emisora/` (la lógica y las pantallas, probadas en el PC y en el navegador) con los drivers de `diag/` y una capa de placa
(`src/placa.c`). `make` deja `build/rt880g-radio.bin`, la imagen completa de 246 bloques que espera el cargador de Radtel.

## Primera versión: solo recepción

| Qué | Cómo |
|---|---|
| Pantalla | ST7789 vertical, 240 × 320, RGB; solo se envían las casillas que cambian |
| Teclado | la matriz y las dos laterales, confirmadas con la orden `K` del diagnóstico: MENU es la verde, EXIT la naranja |
| Receptor | BK4819 A en FM (también el modo APRS), por las rutas de fábrica; RSSI y silenciador cada 100 ms |
| Altavoz | solo con el silenciador abierto: ruido < 40 y glitch < 60, lo medido en la radio |
| GPS | 9600 bd, al decodificador de la emisora |
| Batería | fórmula de fábrica, de 6,8 a 8,4 V |
| Flash externa | **solo lectura**: `nor_inicio(…, 0)`, `memoria_tic(…, 0)`, y además la placa corta cualquier orden que no sea leer (`policy_nor`) |
| **Emisión** | **ninguna**. La PTT solo avisa. Lo que la emisora quisiera emitir se descarta, y `policy.c` del diagnóstico no deja abrir las puertas de TX ni escribir los registros de emisión del BK4819 |

Sin AM, SSB ni CW por ahora (el altavoz se calla en esos modos), sin radio comercial (SI4732), sin enlace con el PC, y
los ajustes no se guardan.

## Pruebas

`test/emu_radio.py` arranca la imagen real en el Cortex-M4 emulado del diagnóstico (`diag/test/emu.py`), con sus mismos
chips simulados y sus reglas (falla si algo pudiera transmitir o escribir la flash). Comprueba que la pantalla se dibuja
entera con `0x36` = `0x00`, guarda la pantalla en PPM y mide la pila que queda.

## Cargar y volver

```
py tools\rt880_carga.py cargar COM3 rt880g-radio.bin --sin-firma
py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin
```
