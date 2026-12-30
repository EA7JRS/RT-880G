<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Calibración fina del cristal (Freq trim)

El cristal del BK4819 se desvía unas décimas de ppm: en 433 MHz, 1 ppm son 433 Hz. Se corrige con
*Ajustes > RADIO > Freq trim* (−5,0 a +5,0 ppm, en décimas), igual que en WAVE-X+ (DM-32). La emisora pide al
sintetizador la frecuencia desplazada lo mismo. La calibración de fábrica no se toca.

El reloj del **procesador** es otra cosa: no tiene cristal y lo afina la emisora sola con el GPS ([ficha 01](drivers/01-mcu-at32f423.md)); no cambia las frecuencias de radio.

Para medir el error, la radio emite una **portadora de calibración con el amplificador de potencia apagado** y un
SDR con referencia GPS mide su frecuencia.

> **Excepción a «la TX sigue cerrada»** (Manuel, 2026-12-30): solo esta portadora, en un firmware aparte
> (`rt880g-portadora.bin`). El BK4819 emite con su PA interno al mínimo y la **polarización del amplificador de la
> placa a cero** (registro `0x36` = `0x0080`): a la toma llegan microvatios. Sin micrófono ni modulación, solo en
> 144–146 y 430–440 MHz y **30 s como mucho**. La emisora sigue sin poder emitir.

## Material

- La carga artificial de 50 Ω (la de 2 W vale: le llegan microvatios) en la toma de antena de la RT-880G.
- El RSPdx-R2 con el reloj del **LBE-1420** como referencia, y su antena cerca de la carga (sin cable entre los dos).
- La batería cargada.

## Pasos

1. Carga `rt880g-portadora.bin` como cualquier firmware (`rt880_carga.py cargar COM3 rt880g-portadora.bin --sin-firma`).
2. Pon la carga en la toma de antena. Con la radio encendida, la luz del teclado parpadea despacio: esperando.
3. Enciende la portadora en 2 m:
   ```
   py tools\rt880_diag.py orden COM3 T145500000
   ```
   Contesta `portadora=si`, `pa=apagado (0x36=0080)`, `max_s=30`. La luz parpadea deprisa mientras emite.
4. En el SDR, centrado cerca de 145,500 MHz con un tramo estrecho (por ejemplo 10 kHz), lee la frecuencia del pico
   con la mayor resolución que dé (1 Hz si se puede). Si tarda, se para sola a los 30 s: repite el paso 3.
5. Para: `py tools\rt880_diag.py orden COM3 X` (o cualquier tecla en la terminal).
6. Calcula:
   ```
   py tools\rt880_diag.py ppm --nominal 145500000 --medida 145500029
   ```
   Da el error en Hz y ppm y el **Freq trim** que lo corrige (en el ejemplo, la radio va 0,2 ppm alta: *Freq trim* −0,2).
7. Repite en 70 cm (`T433500000`, `--nominal 433500000`). El error en ppm debe salir casi igual en las dos bandas;
   si no, apunta los dos: puede que haga falta un ajuste por banda.
8. Vuelve a cargar `rt880g-radio.bin` y pon el valor en *Ajustes > RADIO > Freq trim*.

> Hoy la emisora **no guarda** los ajustes: al apagarla, *Freq trim* vuelve a 0. Hasta que lo haga, apunta el valor.

## Comprobación

Con *Freq trim* puesto, el LBE-1420 en la misma frecuencia (portadora GPS) y la RT-880G recibiéndola, la línea `rx`
de la escucha no debe cambiar. La comprobación buena llega cuando la emisora emita: la portadora debe salir en la
frecuencia exacta.

## Qué garantiza el firmware

`portadora/src/policy.c` y su prueba, `portadora/test/emu_portadora.py` (escrita aparte, en el Cortex-M4 emulado):

| Regla | Comprobado |
|---|---|
| `0x36` solo `0x007F` (apagado) o `0x0080` (polarización 0) | cualquier otro valor es un fallo |
| `0x30` en TX solo `0xC1FA` (sin micrófono) | |
| Una sola puerta de TX, la de la banda (VHF bit 3, UHF bit 2) | |
| Solo 144–146 y 430–440 MHz | 100, 147, 429,99, 446 y 28,5 MHz rechazadas |
| Para sola a los 30 s; con X o cualquier tecla; si el sintetizador no engancha | |
| Al parar, el PA primero (`0x36`), luego `0x30` y `0x33` | |
| Pines del amplificador de HF, 29/50 MHz y micrófono cerrados; la flash no se toca | |
