# La emisora en la RT-880G

`emisora/` (la lógica y las pantallas, probadas en el PC y en el navegador) con los drivers de `diag/` y una capa de placa
(`src/placa.c`). `make` deja `build/rt880g-radio.bin`, la imagen completa de 246 bloques que espera el cargador de Radtel.

## Primera versión: solo recepción

| Qué | Cómo |
|---|---|
| Reloj | **120 MHz** con el PLL desde el HICK (`src/reloj.c`; sin cristal externo, como la 1.16). Si el PLL no arranca, sigue a 8 MHz y lo dice por el cable |
| Pantalla | ST7789 vertical, 240 × 320, RGB; solo se envían las casillas que cambian. SCK y MOSI directos al registro |
| Teclado | la matriz y las dos laterales, confirmadas con la orden `K` del diagnóstico: MENU es la verde, EXIT la naranja. Se lee cada 10 ms también mientras se pinta la pantalla, y las pulsaciones se aplican al terminar |
| Receptor | BK4819 A en FM (también el modo APRS), por las rutas de fábrica; RSSI y silenciador cada 20 ms |
| APRS 1200 | el audio del receptor por PA5: TMR3 dispara el ADC1 12 000 veces por segundo y el DMA1 lo deja en un anillo de 512 muestras (43 ms; `src/audio.c`). En el modo APRS con *Modem* en AFSK 1200 va al decodificador de siete decisores de la emisora (`modem.c`), y las tramas a la lista de estaciones y a los mensajes. Las laterales y la batería se leen entre medias con el grupo *preempt* del ADC |
| Silenciador | la lógica de WAVE-X+ (`src/silen.c`): abre por el ruido del BK4819 (52 a 22 en los niveles 1 a 9, medido con el LBE-1420), aprende el canal vacío por tramos de 10 MHz, 240 ms de cola. El S-meter marca S0 con el silenciador cerrado |
| Radio FM comercial | SI4732 (`src/si_fm.c`), con búsqueda de emisoras; el audio pasa por el conmutador U501 (PC4). Lateral inferior o F > FM |
| Teclas | laterales: central A/B (mantenida, BAND), inferior radio FM comercial (mantenida, THEME); `*` modo (mantenida, bloqueo), `#` VFO/MR; ▲ ▼ mantenidas, SCAN |
| Ajustes | ARS por región IARU, *Backlight*, *Key light* y *Freq trim* (corrección del cristal, [CALIBRACION-CRISTAL](../docs/CALIBRACION-CRISTAL.md)). se **guardan en la flash** a los 2 s de cambiarlos ([GUARDADO](../docs/GUARDADO.md)); el VFO a los 15 s y los mensajes a los 5 s |
| GPS | 9600 bd, al decodificador de la emisora. A los 10 s dice por el cable si contesta (`GPS: contesta (RT-880G)`) o no (`GPS: no contesta`: una RT-880 sin GPS, o el GPS no va). Con sus ráfagas de cada segundo **afina el reloj del procesador** (HICK, `src/afina.h`): de ±2 % a unos ±0,15 % |
| Batería | fórmula de fábrica, de 6,8 a 8,4 V |
| Flash externa | **escribe solo en nuestras dos zonas** (`0x0E0000`–`0x0FFFFF` y `0x3E0000`–`0x3FFFFF`), con tres barreras: el driver (`nor.c`), la placa, que corta cualquier programar o borrar cuya dirección no empiece en esas zonas y el registro 1 si no es volátil, y **el propio chip, que protege la calibración** (registro 1 = `0x68`, volátil: `0x000000`–`0x001FFF`) tras comprobar que su protección funciona. Solo con un Winbond y con la batería por encima de 7,0 V; si no, *NOT SAVING* y solo lectura |
| **Emisión** | **ninguna**. La PTT solo avisa. Lo que la emisora quisiera emitir se descarta, y `policy.c` del diagnóstico no deja abrir las puertas de TX ni escribir los registros de emisión del BK4819 |

AM, USB, LSB y CW, de 28 MHz arriba; por debajo falta el SI4732. Sin enlace con el PC.
Sin el decodificador de DSC de onda media y corta (`src/sin_audio.c`): no tiene aún audio en esta radio. El de la
identificación de VOR y el de APRS se turnan la misma RAM (`radio.ld`): nunca van a la vez. La pila mínima pasa de 8 a 6 KB (usa como mucho 1,3 KB).

## Pruebas

Lo probado en la radio, en [COMPROBACIONES](../docs/COMPROBACIONES.md).

`test/emu_radio.py` arranca la imagen real en el Cortex-M4 emulado del diagnóstico (`diag/test/emu.py`), con sus mismos
chips simulados y sus reglas (falla si algo pudiera transmitir o escribir la flash). Comprueba que la pantalla se dibuja
entera con `0x36` = `0x00`, guarda la pantalla en PPM y mide la pila que queda. Además:

- el PLL pasa a 120 MHz con 3 ciclos de espera de la flash, y nunca por encima de 120 MHz con la LDO en 1,2 V;
- la primera pantalla llega antes de 30 millones de instrucciones (a 8 MHz serían ~4 s: el perro guardián salta a los ~6,5 s);
- ARRIBA mantenida llega a `mando_tecla()`;
- dice que hay GPS con el GPS simulado, y que no hay sin él (`EMU_SIN_GPS=1`, la RT-880);
- con el VFO en 144,800 MHz y APRS, una baliza AFSK 1200 por el anillo del DMA (simulado: ADC1, DMA1 y TMR3) llega
  entera a `aprs_oida()` sin perder muestras, con una muestra cada 10 000 instrucciones (también pasa con 6000:
  `EMU_INSTR_MUESTRA=6000`).

## Qué dice por el cable

Al arrancar escribe su versión y el reloj (`reloj 120 MHz (PLL)`, o `reloj 8 MHz` si el PLL no arranca). No contesta a
las órdenes del diagnóstico. Para verlo, escuchar con la radio apagada y encenderla:

```
py tools\rt880_diag.py escucha COM3
```

Mientras recibe, una línea por segundo:

```
rx 145500 kHz  dBm -83  ruido 75  glitch 110  suelo -84  sql 4  cerrado
fm 98000 kHz  dBm -66  snr 29
```

Con ella se ajustan los umbrales del silenciador (`src/silen.c`). Con generador, el SINAD se mide con
`rt880_diag.py sinad` ([MEDIDA-SINAD](../docs/MEDIDA-SINAD.md)).

## Portadora de calibración

`../portadora/` es un firmware aparte, `rt880g-portadora.bin`, que solo emite una portadora sin modular con el
amplificador apagado, en 144–146 y 430–440 MHz y 30 s como mucho, para medir el error del cristal con un SDR
([CALIBRACION-CRISTAL](../docs/CALIBRACION-CRISTAL.md)). La emisora sigue sin emitir nada.

## Cargar y volver

O con el [instalador web](../instalador/README.md) (Chrome o Edge), sección *Firmware*. Por el cable:

```
py tools\rt880_carga.py cargar COM3 rt880g-radio.bin --sin-firma
py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin
```
