# 06 · Pantalla ST7789 · 240×320, 16 bits

| Señal | Pin |
|---|---|
| CS / SCK / MOSI | PA15 / PB3 / PB5 |
| DC / RESET | PC13 / PC14 |
| Luz | PA4, PWM con TMR14_CH1 |

- Módulo rotulado XMZ024B063A0 en el esquema V2 [B]. La salida de datos (SDO) no está conectada: **no se puede leer la pantalla** ni su identificador.
- Fábrica: SPI3, AF6, modo 2, unos 12 MHz. fagci: SPI1, AF5, 33,75 MHz con DMA. A 18,75 MHz, con su configuración, le quedó en negro [C].
- **La emisora, desde el 2026-12-30** (`radio/src/placa.c`): SPI3 por hardware en AF6 (PB3 SCK, PB5 MOSI; manual de referencia 2.04, tabla 6-2), maestro, solo emisión por una línea, **modo 0** (el de los bits a mano, comprobado en la radio), CS (PA15) y DC (PC13) por programa, a PCLK1 / 4 = **30 MHz** (la hoja admite 62,5; sus armónicos, 120, 150, 420 y 450 MHz, quedan fuera de 2 m y 70 cm). Órdenes en tramas de 8 bits; los puntos, en tramas de 16 bits por el canal 2 del DMA1 (DMAMUX 15, SPI3_TX), una fila por transferencia. Unas 3,5 veces más rápido que los bits a mano (unos 8 Mbit/s). La imagen sale idéntica en la emulación. Con `-DPANTALLA_SPI=0` se vuelve a los bits a mano. El diagnóstico sigue con los bits a mano.
- **SPI3 por hardware, apagado (2026-12-30):** en la radio de Manuel la pantalla quedó en negro con todo lo demás en marcha [A]. Vuelve a los bits a mano (`PANTALLA_SPI 0`), los de la 0.0.2 y el diagnóstico. **Causa sin confirmar**; sospechas, por orden [H]:
  1. *Fuerza de las patillas.* PB3 y PB5 van con la normal (`ODRVR`, 4 mA): a 30 MHz el medio ciclo son 16,7 ns, y con los 30–50 pF del cable plano los flancos quizá no lleguen. Los bits a mano son varias veces más lentos.
  2. *La línea DC.* Si `BF` tarda en subir tras escribir el dato, `spi_libre()` cree que ya ha salido y DC o CS cambian a mitad de byte: ninguna orden se entendería.
  3. *Reloj suelto.* Con el SPI parado para cambiar el ancho, SCK puede quedar al aire con CS bajo.
  La emulación da el SPI por listo siempre y no modela flancos: no puede ver ninguna de las tres. Antes de volver a encenderlo, probarlo en la radio desde el diagnóstico, variante a variante.
- Arranque habitual: `0x11`, `0x3A`=`0x55` (RGB565), `0x36`, `0x29` [C].
- **Hoja del ST7789VW 1.0** (F33) [A]: ciclo de escritura serie de 16 ns como mínimo (62,5 MHz) y 40 ns de CS en alto; el reset, 10 µs en bajo como mínimo y 5 ms antes de la primera orden; 120 ms entre *Sleep Out* (`0x11`) y un *Sleep In*. **`0x3A` debe ser `0x55` para escribir 16 bits por píxel**: hasta el 2026-12-30 se mandaba `0x05`, que da los mismos 16 bits por el SPI pero deja sin poner el formato de la interfaz RGB. **Reposo** (desde el 2026-12-30, `radio/src/reposo.h`): con la luz apagada, `0x28` y `0x10` (SLPIN para el convertidor DC/DC, el oscilador y el barrido; la memoria guarda la imagen) y nada más por el SPI; al volver, `0x11`, 5 ms y `0x29`, respetando los 120 ms entre SLPOUT y SLPIN. El ritmo de refresco se elige con `0xC6` (FRCTRL2; `0x0F` = 60 Hz): otra palanca contra el ruido de la pantalla.
- **`0x36` (MADCTL), visto en la radio de Manuel el 2026-12-29 [A]:** con `0xA8` (la secuencia de uv98) la imagen sale girada 90° a la izquierda (el punto 0,0 abajo a la izquierda) y con el rojo y el azul cambiados. Con **`0x00`**, el ajuste vertical de 240 × 320 en orden RGB, **las ocho barras salen verticales, en su orden y con el cuadrado rojo arriba a la izquierda**: confirmado en la radio de Manuel el 2026-12-29 con el diagnóstico `dd9e71fb…` [A]. El punto 0,0 queda arriba a la izquierda, como en `emisora/gui/lienzo.h`.
- Desplazamiento vertical por hardware (`0x33`, `0x37`): sirve para la cascada sin reenviar la imagen.

## La pantalla es la mayor fuente de ruido propio

Datos de fagci en 437–441 MHz [C]:

| Situación | Subida del RSSI |
|---|---|
| Refresco de una zona de 240×32 | +11 a +32 unidades |
| 0,5 ms después de un refresco | +39 |
| 2,5 ms después | +13 |
| 5 ms después | normal |

El BK4819 cuenta 0,5 dB por unidad, según la equivalencia que usa el propio fagci (12 unidades ≈ 6 dB). Serían **hasta unos 19 dB de sensibilidad perdida** durante el refresco. Se comprobará en el equipo.

## Qué mejoraremos

- **Refresco mínimo**: solo las zonas que cambian, con presupuesto de bytes por segundo.
- **Coordinación con la radio**: con señal débil o al medir, la pantalla espera.
- Reloj de SPI elegido según la frecuencia sintonizada, para alejar sus armónicos.
- Flancos suaves en SCK y MOSI (menor fuerza de salida).
- Sin framebuffer completo: bandas de 8 a 16 líneas (3,8 a 7,7 KB).
- Legibilidad al sol y tema nocturno rojo o tenue para navegación.
