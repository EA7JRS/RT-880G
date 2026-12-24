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

## Secuencia segura de TX (requisito nuestro)

1. Comprobar permiso: banda autorizada, calibración válida, PLL listo, batería suficiente y **que no se esté cargando por USB-C** (podría [quemar el cargador](../DESMONTAJES.md)).
2. Silenciar el audio y poner el PA a cero.
3. Conmutar la ruta y el relé. **Esperar su asentamiento**: el relé es de la familia G6K, con 3 ms como máximo según su hoja, a lo que hay que sumar margen.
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
