<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# KISS por el cable: la RT-880G como TNC

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

Desde la **0.0.6**. Con *Settings > System > Cable* en **KISS TNC**, el cable de programación hace de TNC KISS para un
programa del PC: PinPoint APRS, APRSIS32, YAAC, Xastir, aprx…

> **Hoy, la mitad.** Lo que la radio oye llega al programa. Lo que el programa manda se recoge entero, pero **no se
> emite**: la emisión sigue cerrada hasta pasar las medidas ([CAMINO-1.0](CAMINO-1.0.md)). En la pantalla sale
> `KISS: TX LOCKED`. **Sin probar en la radio**: pasa en el PC y en la emulación.

## Cómo se pone

1. En la radio: *Settings > System > Cable* > **KISS TNC**. Se guarda: al encender sigue en KISS.
2. La radio, en **modo APRS** en la frecuencia que se quiera (144,800 MHz en Europa): el decodificador solo trabaja
   en ese modo.
3. En el programa: TNC **KISS** por puerto serie, el `COM` del cable, **115200 baudios, 8N1**, sin control de flujo.
   Sin órdenes de arranque: la radio ya está en KISS y no hay que «entrar» en él.

| Programa | Dónde |
|---|---|
| PinPoint APRS | *Setup > TNC*: KISS, puerto serie y 115200 |
| APRSIS32 | puerto nuevo de tipo *Simply(KISS)* |
| YAAC | puerto *Serial TNC*, en modo KISS |
| Xastir | interfaz *Serial KISS TNC* |
| aprx (sat-aprs) | `<interface>` con `serial-device /dev/ttyUSB0 115200 8n1 KISS` |
| **Dire Wolf** | no hace falta: Dire Wolf es el módem, y lo que pide es el audio de la radio, no un TNC |

Para volver a las herramientas de prueba (`traza.py`, `aprs_oidas.py`): *Cable* > **Trace**. La carga del firmware
(`rt880_carga.py`, el instalador web) no depende de este ajuste: habla con el cargador de Radtel.

## Qué hace

| | |
|---|---|
| **De la radio al PC** | cada trama oída, al momento, como trama de datos del puerto 0: AX.25 sin banderas ni FCS. También las que se recuperan con **FX.25** o **IL2P**, y las que se arreglan cambiando bits dudosos: un TNC corriente las pierde |
| Repetidas | la misma trama por AX.25 y por su bloque de FX.25 sale **una vez** |
| Por el cable, en KISS | **solo** tramas KISS. La traza de texto calla: para el programa sería basura |
| **Del PC a la radio** | tramas de datos del puerto 0, de hasta 330 bytes. Se comprueba que sean AX.25 (direcciones bien escritas) |
| Órdenes | TXDELAY, P, SlotTime, TXtail y FullDuplex se guardan hasta apagar; SetHardware y «salir de KISS» se aceptan y no hacen nada |
| Otros puertos | solo hay el 0; lo de otro puerto se descarta |

Los parámetros arrancan con los valores de Dire Wolf: TXDELAY 300 ms, P 63, ranura de 100 ms y cola de 100 ms.

## Como el WX3in1

El [WX3in1 Plus 2.0](https://github.com/EA7JRS/wx3in1) de Manuel hace lo mismo por sus puertos serie, y sirve de
modelo y de pareja de pruebas en el aire:

| WX3in1 (*Ext. interfaces > KISS*) | RT-880G |
|---|---|
| *KISS direction*: *RF->serial* | lo de hoy: lo oído va al PC |
| *KISS direction*: *both* | con la emisión abierta: además, lo del PC sale por radio |
| *Check for serial->RF packet correctness* | siempre puesto: una trama que no es AX.25 no pasa (`kiss_mira()`) |
| *KISS baudrate* | fijo, 115200 |

Al abrir la emisión, *Cable* tendrá las dos direcciones por separado, como el WX3in1: *KISS RX* y *KISS TNC*.

## Cuando se abra la emisión

Falta solo el último paso: la trama que llega del PC pasará a la misma cola que la baliza, y saldrá con canal libre
(silenciador cerrado y sin portadora de datos), con la espera de ranura y la persistencia que haya pedido el programa,
y con el FEC de *APRS > FEC*. Es como lo hace WAVE-X+ en el DM-32, y se hará igual. El tope sigue siendo el de
siempre: no se emite fuera de las bandas y segmentos permitidos.

## Por dentro

- `radio/src/kiss.c`: el protocolo, en C puro (`radio/test/test_kiss.c`: ida y vuelta de 2000 tramas al azar,
  órdenes, escapes mal hechos, tramas largas y 200 000 bytes de basura).
- `radio/src/cable.c`: lo que llega del PC entra por el **DMA** a un anillo de 512 bytes (canal 3 del DMA1, petición
  `0x72` del USART6). La emisora no usa interrupciones, y a 115200 Bd un byte dura menos que una vuelta del programa.
  Registros, de la [biblioteca de Artery](https://github.com/ArteryTek/AT32F423_Firmware_Library) (`at32f423_dma.h`,
  `at32f423_usart.h`); no se copia código suyo.
- El ajuste `cable` ocupa un byte de relleno de los ajustes guardados: lo guardado con versiones anteriores sigue
  valiendo, y dice *Trace*.
- RAM: 0,9 KB (el anillo y una trama).

## Qué probar en la radio

1. *Cable* > *KISS TNC*, modo APRS en 144,800. PinPoint (o el programa que sea) abre el puerto a 115200.
2. El DM-32 manda una baliza: la estación aparece en el programa y en la lista de la radio.
3. Con *APRS > FEC* del DM-32 en FX.25 y en IL2P: también llega, y una sola vez.
4. Desde el programa, mandar un mensaje o una baliza: en la radio, `KISS: TX LOCKED`, y no emite (el LED no se pone
   rojo).
5. Apagar y encender: sigue en KISS, y el programa no recibe texto suelto al arrancar la radio.
6. *Cable* > *Trace*: `py tools\traza.py COM3` vuelve a dar líneas.
