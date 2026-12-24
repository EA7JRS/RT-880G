# 07 · Flash externa W25Q32 · 4 MB

SPI2 (AF5): PB12 CS, PB13 SCK, PB14 DO, PB15 DI. Identificador leído por fagci: `0x856016`, que no es el de Winbond: monta un **compatible** [C]. No hay que rechazar chips por el fabricante.

| Zona | Contenido | Trato |
|---|---|---|
| `0x000000` | **Calibración de fábrica** (4 KB). La herramienta de F3 usa también `0x1000` | nunca escribir |
| siguiente | Canales, ajustes y voces de fábrica | no tocar sin copia |
| `0x3E0000`–`0x3FFFFF` | fagci guarda aquí su estado | zona candidata para la nuestra |

## Copia de seguridad, obligatoria antes del primer cambio

El firmware de fábrica permite leer la flash externa por el cable en bloques de 1 KB (orden `0x52`), 4096 bloques en total [B]. **Hay que hacerla con el firmware de fábrica todavía instalado**, dos veces, y comparar ambas.

Esa copia no incluye la flash interna del MCU ni el bootloader. Contiene datos personales (indicativo, canales, posición): **no se sube al repositorio**.

## Reglas de tiempo

fagci necesitó 10 µs tras el CS de habilitación de escritura y 100 µs antes de consultar BUSY [C].

## Qué mejoraremos

- Ajustes en anillo con versión, número de secuencia y CRC32: un corte de batería al escribir deja válido el registro anterior.
- Escritura diferida y agrupada, **nunca durante TX**.
- Zonas protegidas por código: el driver rechaza escribir la calibración.
- Exportar e importar canales en un formato abierto y documentado.
