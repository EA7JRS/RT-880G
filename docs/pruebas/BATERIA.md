<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Curva de descarga de la batería

Para que el porcentaje de la radio diga la verdad. Hoy baja en línea recta de 8,4 V (100 %) a 6,8 V (0 %), y una batería de litio no se descarga así: pasa casi todo el tiempo entre 7,2 y 7,8 V. Con esta tabla rellena se cambia la recta por la curva real ([ficha 12](../drivers/12-alimentacion-carga.md)).

## Cómo se hace

1. **Batería llena**, recién sacada de la base con la luz verde.
2. Radio encendida y **solo escuchando**, siempre igual: la misma frecuencia, el mismo volumen y la misma luz de pantalla. Apúntalo abajo.
3. **Cada 30 minutos**, abre DIAG (menú F, cuarta página, `0`) y apunta la tensión y el porcentaje. Si te saltas una lectura no pasa nada: apunta la hora real.
4. **Desde 7,2 V, cada 10 minutos**: el final va deprisa y es lo que más importa.
5. Sigue hasta que la radio se apague sola. Apunta la última lectura que veas y la hora del apagado.
6. No hace falta hacerlo seguido: puedes apagar y seguir otro día. Apunta la pausa en «Notas» y no cargues entre medias.

El multímetro es opcional: si lo usas, mide en los contactos de la batería nada más quitarla, y vuelve a ponerla.

## Condiciones

| Dato | Valor |
|---|---|
| Fecha | |
| Versión del firmware (*ABOUT*) | |
| Batería | RB-6D880, 2400 mAh |
| Frecuencia y modo | |
| Volumen | |
| *Backlight* (luz de la pantalla) | |
| GPS con posición | sí / no |
| Temperatura aproximada | |

## Lecturas

| Hora | Minutos desde el inicio | DIAG: voltios | DIAG: % | Multímetro (opcional) | Notas |
|---|---|---|---|---|---|
| | 0 | 8,4 | 100 | 8,40 | recién cargada (2027-01-01) |
| | 30 | | | | |
| | 60 | | | | |
| | 90 | | | | |
| | 120 | | | | |
| | 150 | | | | |
| | 180 | | | | |
| | 210 | | | | |
| | 240 | | | | |
| | 270 | | | | |
| | 300 | | | | |
| | 330 | | | | |
| | 360 | | | | |
| | 390 | | | | |
| | 420 | | | | |
| | 450 | | | | |
| | 480 | | | | |
| | | | | | |
| | | | | | |
| | | | | | |
| | | | | | |
| | | | | | |
| | | | | | |

Añade las filas que hagan falta.

## El final

| Dato | Valor |
|---|---|
| Hora en que aparece *NOT SAVING: LOW BATTERY* (por debajo de 7,0 V deja de guardar ajustes) | |
| Última lectura antes de apagarse: voltios y % | |
| Hora del apagado | |
| **Duración total en escucha** | |

## Qué se hará con ella

- El porcentaje pasará a ser **tiempo que queda**: 50 % será la mitad de la duración medida, no la mitad de la tensión.
- Se revisará el 0 %: hoy está en 6,8 V y puede que la radio se apague antes o después.
- Saldrá la **autonomía en escucha**, que irá al manual.

Emitiendo la batería dura menos y la tensión cae al pulsar: esa prueba se hará cuando la emisión esté abierta.
