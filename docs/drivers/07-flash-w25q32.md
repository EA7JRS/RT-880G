# 07 · Flash externa W25Q32 · 4 MB

SPI2 (AF5): PB12 CS, PB13 SCK, PB14 DO, PB15 DI. Identificador leído por fagci: `0x856016`, que no es el de Winbond: monta un **compatible** [C]. Una RT-880 [fotografiada](../DESMONTAJES.md) lleva PUYA P25Q32SH. No hay que rechazar chips por el fabricante.

| Zona | Contenido | Trato |
|---|---|---|
| `0x000000` | **Calibración de fábrica** (4 KB). La herramienta de F3 usa también `0x1000` | nunca escribir |
| siguiente | Canales, ajustes y voces de fábrica | no tocar sin copia |
| `0x3E0000`–`0x3FFFFF` | fagci guarda aquí su estado | zona candidata para la nuestra |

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

fagci necesitó 10 µs tras el CS de habilitación de escritura y 100 µs antes de consultar BUSY [C].

## Qué mejoraremos

- Ajustes en anillo con versión, número de secuencia y CRC32: un corte de batería al escribir deja válido el registro anterior.
- Escritura diferida y agrupada, **nunca durante TX**.
- Zonas protegidas por código: el driver rechaza escribir la calibración.
- Exportar e importar canales en un formato abierto y documentado.
