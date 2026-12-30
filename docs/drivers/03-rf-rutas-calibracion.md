# 03 · Rutas RF, transmisión y calibración

> Esta es la parte que puede dañar el equipo o emitir fuera de norma. Nada de esta ficha se activa hasta superar las pruebas de recepción y con **carga artificial**.

## Conmutación

Hay un relé mecánico (K200, gobernado por PF0) y conmutadores electrónicos en el registro `0x33` del BK4819 A [B].

**Recepción, según el selector de fábrica 1.16 [B]**

| Frecuencia | Bits RX del registro `0x33` | Ruta | Relé PF0 |
|---|---|---|---|
| 18–64 MHz | `0x01` | HF | alto |
| 64–260 MHz | `0x10` | VHF | bajo |
| 260–660 MHz | `0x20` | UHF | bajo |
| 660–840 MHz | — | **sin ruta** | — |
| 840–1300 MHz | `0x02` | 800 | alto |

**Transmisión [B]**

| Frecuencia | Puertas |
|---|---|
| 18–32 MHz | PC15 alto, PB11 bajo |
| 32–260 MHz | `0x33` bit 3 (VHF) |
| 260–660 MHz y 840–1300 MHz | `0x33` bit 2 (UHF) |

El manual de fábrica solo declara TX en **18–32, 136–174 y 400–520 MHz** [C]: que haya puerta para 50 o 70 MHz no significa que haya filtro. Un tercero lo midió: en 70 MHz el segundo armónico sale casi igual que la señal, y en 50 MHz solo sale el armónico ([medidas](../DESMONTAJES.md)). **Bloqueadas.** En 70 cm, −28,9 dBc: es lo primero que hay que medir en la puerta P3.

Que el selector llegue a 1300 MHz **no demuestra** que la placa rinda ni que emita limpio ahí.

**Contrastado con el esquema (F35, abril de 2025) [A]:** las puertas de la tabla cuadran una a una con sus patillas ([ficha 02](02-bk4819.md#contraste-con-el-manual-de-registros-de-beken-v11-mayo-de-2022-f34-a)). Las etapas finales de V, U y HF solo reciben polarización si está abierta su puerta (V-TXPOWER-EN, U-TXPOWER-EN o HF-TXPOWER-EN, PC15).

**Control de potencia:** `0x36` no fija la potencia a mano, sino la **consigna de un lazo** que mide la corriente de los finales en cuatro resistencias de 0,39 Ω en paralelo (unos 0,1 Ω). Con la consigna a 0, los finales no tienen polarización: respalda la portadora de calibración sin PA.

### Por qué HF sale sucia

De 18 a 32 MHz hay **un solo filtro paso bajo** (L405, L406 y L407) para todas las bandas. Tiene que dejar pasar 32 MHz, y el segundo armónico de 17 m cae en 36: casi dentro. Además, la antena se une al relé por un condensador de **100 pF** (C283), que a 18 MHz son 88 Ω y a 28 MHz, 57 Ω: frena más la fundamental que el armónico.

Explica las [medidas](../DESMONTAJES.md): peor cuanto más baja la banda (−20,7 dBc en 17 m, −36,2 en 10 m) y menos potencia abajo (1,4 W frente a 3,5). **Es de la placa y el firmware no puede arreglarlo**: confirma los [filtros externos](../normas/ESPURIAS.md).

## Relé K200: Omron G6K-2F-Y, 5 V

Modelo leído en una [foto](../DESMONTAJES.md) de una RT-880. Datos de la hoja K106-E1-11 [A]:

| Parámetro | Valor |
|---|---|
| Bobina | 5 V, 21,1 mA, 237 Ω, unos 100 mW; actúa con 4 V como máximo |
| Tiempo | **3 ms como máximo** en cada sentido; típico, 1,2 a 1,8 ms |
| Rebotes | típico, 0,1 a 0,8 ms más (leído en la gráfica, a 23 °C) |
| Contactos | 2 A de paso; 1 A al conmutar |
| Vida | 50 millones de maniobras sin carga; 100 000 a carga nominal |
| Ritmo | 10 maniobras por segundo como máximo |
| Pérdida a 100 MHz | 0,18 dB |
| Aislamiento a 100 MHz | unos 46 dB |

- **Espera de 10 ms** tras moverlo: cubre los 3 ms, los rebotes y una batería baja.
- **Nunca se mueve con potencia.** Con 10 W pasan 0,45 A, y con mala antena puede llegar al doble, casi el máximo de conmutación.
- En VHF y UHF PF0 está bajo: el relé queda **en reposo** y no gasta: Q119 lo activa con PF0 alto [A, F35]. En HF y en 800 MHz consume 21 mA continuos.
- Omron avisa de que mantenerlo activado mucho tiempo sin maniobrar puede ensuciar los contactos. En HF conviene soltarlo al cambiar de banda o apagar, no dejarlo fijo sin motivo.
- La hoja **termina en 100 MHz**. En 145 y 435 MHz el aislamiento será menor y no hay cifra del fabricante: se mide en nuestro equipo. Importa porque es lo que separa los filtros de HF y de V/U.

## Secuencia segura de TX (requisito nuestro)

1. Comprobar permiso: banda autorizada, calibración válida, PLL listo, batería suficiente y **que no se esté cargando por USB-C** ([ficha 12](12-alimentacion-carga.md)).
2. Silenciar el audio y el SI4732 ([ficha 04](04-si4732.md)), y poner el PA a cero.
3. Conmutar la ruta y el relé. **Esperar 10 ms** a que se asiente.
4. Releer `0x33`, `0x38`, `0x39` y `0x30`. Si algo no coincide, abortar.
5. Subir el PA en rampa.
6. Al soltar, por tiempo máximo o ante cualquier error: PA a cero **primero**, luego ruta y vuelta a RX.

## Calibración de fábrica

En la flash externa, al principio, marca `0x9A` en el primer byte [B]. Palabras de 16 bits *little-endian*.

| Desplazamiento | Contenido |
|---|---|
| 8–11 | Filtros de audio TX 300 Hz / 3 kHz y RX 300 Hz / 3 kHz |
| 12, 14 | Umbrales de VOX |
| 16–30 | 15 puntos de batería |
| 31 | Corrección del ADC (valor − 128) |
| 32 + banda × 112 | Registro de cada una de las 15 bandas |

Dentro de cada banda:

| Desplazamiento | Contenido |
|---|---|
| +0 | Corrección de frecuencia (valor − 32768) |
| +2…+8 / +9…+15 | Bloque ancho / estrecho: micrófono, desviación (+1), CTCSS (+3), DCS (+4), volumen (+5) |
| +16…+31 / +32…+47 | Potencia alta / baja, 16 puntos |
| +48…+79 | Ruido y squelch en ancho |
| +80…+111 | Ruido y squelch en estrecho |

Bandas, en orden: 136–174, 400–480, 18–64, 64–136, 174–240, 240–320, 320–400, 480–560, 560–640, 840–920, 920–1000, 1000–1080, 1080–1160, 1160–1240 y 1240–1300 MHz. El selector de fábrica nunca elige la última [B].

**No se conoce ninguna suma de comprobación** del bloque: la marca `0x9A` no detecta un dato corrupto.

## Qué mejoraremos

- **Solo lectura.** Nuestro firmware nunca escribe la calibración original. Los ajustes propios van aparte, con CRC y vuelta a los valores de fábrica.
- Validación al arrancar (marca, rangos y continuidad entre puntos). Si falla, **se bloquea la TX y se sigue recibiendo**.
- Interpolación de potencia entre puntos.
- Límite de tiempo de TX siempre activo, reducción de potencia con batería baja e inhibición con PLL sin enganchar.
- TX habilitada solo en los [segmentos de radioaficionado](../normas/BANDAS.md); por defecto, ninguno más.
