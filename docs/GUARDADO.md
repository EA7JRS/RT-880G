# Guardar en la flash externa

Código: [`emisora/src/guarda.c`](../emisora/src/guarda.c) y [`emisora/gui/memoria.c`](../emisora/gui/memoria.c). La memoria está descrita en [07-flash-w25q32](drivers/07-flash-w25q32.md). Probado con una flash simulada; **falta el driver de la radio**.

## Dónde

Solo en los últimos 128 KB (`0x3E0000`–`0x3FFFFF`). El código no escribe ni borra fuera de ahí, así que la calibración de fábrica queda intacta. Antes de activarlo en una radio hay que comprobar, en la copia de su flash, que esa zona está vacía.

| Qué | Desde | Sectores | Registro | Guardados por vuelta |
|---|---|---|---|---|
| Ajustes y MOB | `0x3E0000` | 8 | 256 B | 128 |
| VFO A y B | `0x3E8000` | 4 | 2 KB | 8 |
| Mensajes | `0x3EC000` | 8 | 4 KB | 8 |

## Cómo

- Cada registro lleva marca, número de orden, versión, largo y CRC-32. Al encender vale el último que esté entero.
- El nuevo va en el hueco siguiente. El anterior no se toca hasta tener el nuevo escrito y releído.
- Los datos se escriben primero y la cabecera al final: un guardado cortado no existe.
- Un sector gastado se salta.
- Lo que se lee se comprueba otra vez: una frecuencia, un modo o un mensaje imposibles no se cargan.

## Cuándo

| Qué | Cuándo |
|---|---|
| Ajustes y MOB | 2 s después del último cambio |
| VFO | 15 s sin tocar la sintonía |
| Mensajes | 5 s sin novedades |

Nunca mientras se transmite ni con la batería baja: espera. Si falla tres veces seguidas, avisa con SAVE FAILED; a las diez, deja de intentarlo hasta que se apague.

Un mensaje que esperaba acuse al apagar vuelve como no confirmado. No se reenvía solo.

## Pruebas

9000 cortes de corriente al azar: siempre queda el registro nuevo o el anterior, enteros. Además, 700 guardados seguidos de cada tipo, sectores gastados y basura de otro firmware.
