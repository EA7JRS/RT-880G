# 07 · Flash externa W25Q32 · 4 MB

SPI2 (AF5): PB12 CS, PB13 SCK, PB14 DO, PB15 DI. Identificador leído por fagci: `0x856016`, que no es el de Winbond: monta un **compatible** [C]. Una RT-880 [fotografiada](../DESMONTAJES.md) lleva PUYA P25Q32SH, y su hoja de datos da justo ese identificador (`85 60 16`) [A]. **La RT-880G de Manuel lleva un Winbond auténtico**: el diagnóstico dio `flash_id=EF4016` (W25Q32) y `flash_estado=000260` (2026-12-29) [A]. Así que el mismo modelo monta chips de fabricantes distintos, y no hay que rechazar ninguno por el fabricante.

### Winbond W25Q32JV-IQ en la radio de Manuel

Según la hoja **W25Q32JV, revisión I (2021-05-04)** [A], `EF 40 16` es el **W25Q32JV-IQ/JQ**. La variante IM/JM daría `EF 70 16`. En la IQ/JQ, **`QE` = 1 viene fijo de fábrica**: WP y HOLD son siempre IO2 e IO3 y no actúan. Encaja con el `02` leído en el registro 2.

| Dato (JV, −40 a 85 °C) | Típico | Máximo | Qué hacemos |
|---|---|---|---|
| Borrar 4 KB | 45 ms | **400 ms** | El driver espera hasta 1 s: vale. |
| Borrar 32 KB / 64 KB | 120 / 150 ms | **1,6 / 2 s** | No cuesta lo mismo que 4 KB: se borra de 4 KB en 4 KB. Con 64 KB habría que subir la espera por encima de 2 s. |
| Borrar el chip | 10 s | 50 s | Orden que el driver no tiene. |
| Programar una página | 0,4 ms | 3 ms | El driver espera hasta 50 ms: vale. |
| Escribir un registro de estado | 10 ms | 15 ms | |
| Reinicio (`66` `99`) | — | 30 µs | Solo tras mirar `BUSY` y `SUS`. |
| Tras alimentar, antes de escribir (`tPUW`) | — | 5 ms | Nada de escribir en los primeros 5 ms. |
| Reloj | — | `03` 50 MHz; resto 133 MHz (3,0–3,6 V) | |
| CS en alto tras borrar o programar | — | 50 ns mínimo | |

**Registros leídos** (`000260`):
- **1 = `00`**: sin protección (`BP`, `TB`, `SEC`, `SRP` a 0).
- **2 = `02`**: `QE` = 1 (fijo en IQ), `SRL`, `CMP` y `LB1`–`LB3` a 0.
- **3 = `60`**: `DRV1`/`DRV0` = 11, fuerza de salida del 25 %, la de serie. **`WPS` = 0.**

**Protección:** con `WPS` = 0 y `CMP` = 0, los 4 KB de la calibración son `SEC` 1, `TB` 1, `BP` 001, es decir registro 1 = **`0x64`**; los 8 KB son `0x68`. Es el mismo valor que en PUYA.

**Escritura volátil:** existe en el JV. Con `50` y luego `01` + un byte, solo cambia el registro 1, sin gastarlo y sin tocar el registro 2 (en el JV, `01` con 8 bits deja el registro 2 como está; las generaciones antiguas borraban `QE` y `CMP`). Se pierde al apagar o con `66` `99`.

**Prohibido, además de lo de abajo:** `WPS` = 1. Con él, tras cada encendido todos los bloques quedan bloqueados (§5.5) y el firmware de fábrica no podría guardar nada.

Las zonas de seguridad del JV son **3 de 256 bytes** (`48`, direcciones `0x1000`, `0x2000` y `0x3000`), no de 1 KB como en PUYA. El diagnóstico ya las lee y las dio vacías (`flash_zona_segura=vacia`). Lee 1024 bytes de cada una porque así son en PUYA; en el JV la dirección da la vuelta cada 256 bytes (§7.2, `48`), así que lee 4 veces los mismos 256 y «vacía» sigue siendo cierto. El CRC sí depende del chip.

| Zona | Contenido | Trato |
|---|---|---|
| `0x000000` | **Calibración de fábrica** (4 KB). La herramienta de F3 usa también `0x1000` | nunca escribir |
| `0x001000`–`0x03FFFF` | Ajustes y canales de fábrica. Al cambiar canales y ajustes desde el teclado y apagar, la 1.16 solo reescribió `0x2000` | no tocar sin copia |
| `0x040000`–`0x0FFFFF` | Vacía, salvo 1 sector en `0x08xxxx` y 2 en `0x0Dxxxx` (este con algo de audio). La fábrica no escribe aquí al usarla | **`0x0E0000`–`0x0EFFFF`: los VOR del mundo; `0x0F0000`–`0x0FFFFF`: los símbolos APRS**, solo si está vacía |
| `0x100000`–`0x33FFFF` | Llena: gráficos o fuentes, por lo que parece (pocas muestras `0x80`) | no tocar |
| `0x340000`–`0x3DCFFF` | **Voces de fábrica**: audio de 8 bits sin signo, centrado en `0x80` | no tocar |
| `0x3E0000`–`0x3FFFFF` | Vacía en fábrica (fagci guarda aquí su estado) | **nuestra zona**: ajustes y mensajes |

El mapa sale de la copia de una RT-880G con el firmware 1.16 (EA7JRS, 2026-12-28): tres copias dobles, con la radio usada entre la segunda y la tercera, comparadas sector a sector. Antes se pensaba poner los VOR en `0x3D0000`, pero ahí está la cola de las voces.

## Copia de seguridad, obligatoria antes del primer cambio

**Se hace con el firmware de fábrica todavía instalado**, dos veces, y se comparan ambas: [guía](../COPIA.md) y `tools/rt880_copia.py`.

| Paso | Trama | Respuesta |
|---|---|---|
| Abrir | `34 52 05 10 9B` | `06` |
| Leer un bloque de 1 KB | `52` + número (2 bytes, 0 a 4095) + suma | los 3 primeros bytes repetidos + 1024 + suma |
| Cerrar | `34 52 05 EE 79` | — |

115200 8N1 y suma simple de los bytes anteriores, sin constante añadida [B]. La herramienta de rampa069 lee sin abrir ni cerrar la sesión; seguimos la secuencia de F2, que es la del programa de Radtel. F2 avisa de que al cerrar, el firmware de fábrica puede guardar cambios que tuviera pendientes.

Esa copia no incluye la flash interna del MCU ni el bootloader. Contiene datos personales (indicativo, canales, posición): **no se sube al repositorio**.

## Reglas de tiempo

Valores del P25Q32SH [A] (F25), de −40 a 85 °C:

| Dato | Típico | Máximo o mínimo | Qué hacemos |
|---|---|---|---|
| Programar una página de 256 bytes | 1,6 ms | 2,5 ms | en segundo plano |
| Borrar página, 4, 32 o 64 KB | 16 ms | 30 ms | en PUYA cuesta lo mismo; en el Winbond JV no (ver arriba) |
| Borrar el chip entero | 96 ms | 160 ms | orden que el driver no tendrá |
| Lectura `03` | — | 55 MHz | por encima, `0B`, hasta 120 MHz |
| Tras alimentar | — | 150 µs | esperar antes de la primera orden |
| Despertar (`AB`) | — | 8 µs | el diagnóstico espera 50 |
| Suspender un borrado (`75`) | — | 30 µs | solo si medirlo demuestra que hace falta |
| CS en alto entre órdenes | — | 30 ns mínimo | |
| Ciclos de borrado / retención | — | 100 000 / 20 años | ajustes en anillo |

- fagci necesitó 10 µs tras el CS de habilitación de escritura y 100 µs antes de consultar BUSY [C]. **La hoja no pide esas esperas**: puede que tape otro fallo. Se empieza con ellas y se quitan midiendo.
- Otros chips compatibles tardan bastante más en borrar. Se espera a BUSY con un tiempo límite amplio, nunca con un retardo fijo de 30 ms.
- Mientras borra o programa, el chip no atiende lecturas (fuentes, voces) ni el identificador. Si el MCU se reinicia a mitad, el nuevo arranque puede encontrarlo ocupado: hay que **esperar a BUSY antes de dar la flash por averiada**.
- Un reinicio del chip (`66` `99`) a mitad de un borrado puede dañar los datos: nunca sin mirar BUSY.

## Protección por hardware

El chip puede negarse a borrar o programar una zona, aunque el firmware se equivoque [A]:

| Zona protegida desde el principio | Registro 1 (CMP y WPS a 0) |
|---|---|
| 4 KB: `0x0000`–`0x0FFF`, la calibración | `0x64` |
| 8 KB: `0x0000`–`0x1FFF` | `0x68` |

Con `50` + `01` el cambio es **volátil**: no gasta el registro y se pierde al quitar la alimentación. **Hecho en la emisora el 2026-12-30** con `0x68` (8 KB), y antes una prueba con `0x44` en nuestro último sector ([GUARDADO](../GUARDADO.md#la-calibración-protegida-por-el-propio-chip)). El plan era:

1. Leer los tres registros (`05`, `35`, `15`) y seguir solo si son los esperados. El diagnóstico ya los da en `flash_estado`.
2. Activar la protección volátil de la calibración y releerla.
3. Antes de pasar al cargador o a otro firmware, retirarla o cortar la alimentación: un reinicio del MCU no la borra, y el firmware de fábrica podría no guardar sus ajustes.

**Prohibidos** en el driver, por ser permanentes o arriesgados:

- `LB1`–`LB3` y `SRP1`: pueden bloquear zonas o registros **para siempre**.
- Tocar `QE`: decide si las patillas WP y HOLD actúan. Si estuvieran al aire en la placa, la flash podría dejar de responder. Escribir el registro 1 (`01`) con 8 bits borra también `QE`, `CMP` y `SRP1` según la hoja: **sin comprobar si pasa igual en modo volátil**, así que se ensaya antes en un chip suelto.
- `WPS` a 1: tras cada encendido todo queda protegido, también para el firmware de fábrica.

Tras cada borrado o escritura se mira `EP_FAIL` (bit 2 de `35`), que avisa de fallo o de zona protegida, y además se relee y compara. En otros fabricantes ese bit no existe o significa otra cosa: la relectura manda.

## Lo que la copia por cable no incluye

El chip tiene aparte **3 zonas de seguridad de 1 KB** (orden `48`) y un número único de 128 bits. No se sabe si Radtel las usa. El diagnóstico lee las zonas y dice solo si están vacías y su suma; si salen con datos, se guardarán aparte antes de instalar nada. El número único no se lee: identifica la radio.

## Qué mejoraremos

- Ajustes en anillo con versión, número de secuencia y CRC32: un corte de batería al escribir deja válido el registro anterior.
- Con registros de 256 bytes en 8 sectores de 4 KB: 128 guardados por vuelta, unos **12,8 millones** hasta agotar el chip.
- Borrado de sector (`20`), que tienen todos. El de página (`81`) es propio de PUYA y no ahorra tiempo: no se usa.
- Dormir la flash ahorra unos 10 µA, nada frente al consumo de la radio: no merece el riesgo de no despertarla.
- Escritura diferida y agrupada, **nunca durante TX**. Si se pulsa la PTT durante un borrado, la espera es de 30 ms como mucho en este chip.
- Batería: el chip solo garantiza su trabajo por encima de 2,3 V y no bloquea la escritura hasta bajar de 1,55 V. En medio puede escribir mal: con batería baja **no se empieza ninguna escritura**.
- Zonas protegidas por código: el driver rechaza escribir la calibración.
- Exportar e importar canales en un formato abierto y documentado.
