# 09 · Teclado, PTT y batería

## Matriz 4×4 [B]

Columnas PB10, PB2, PB1 y PB0; filas PC10, PC11, PC12 y PD2 con resistencia a positivo. Tecla pulsada = fila a nivel bajo.

Fábrica usa salidas *push-pull*. F2 propone **drenador abierto**, que evita un cortocircuito entre columnas al pulsar varias teclas: lo adoptamos si la placa lo permite.

## Teclas laterales por ADC (PC2) [B]

| Lectura (12 bits) | Tecla |
|---|---|
| 0–1884 | Lateral inferior (medida en F2: 1308) |
| 1885–2716 | Segunda PTT (medida en F2: 2458) |
| 2717–3541 | Tecla superior (medida en F2: 2987) |
| 3542–4095 | Ninguna |

Medidas tomadas en una UV-98 Plus. **En la RT-880G de Manuel (2026-12-29) [A]**: 1312 la inferior y 2454–2456 la otra; sin tecla, 4092–4095. No tiene una tercera lateral: el tramo «superior» no aparece. El esquema (F35) lo clava: 10 kΩ a 3,3 V y 4,7 kΩ / 15 kΩ a masa dan **1309 y 2457**; la tercera, de 27 kΩ (2988), va en un conector aparte. Las 16 teclas de la matriz, confirmadas con la orden `K` del diagnóstico: **MENU es la verde (izquierda) y EXIT la naranja (derecha)**. Dos teclas a la vez dan valores intermedios que **pueden parecer otra**: la segunda PTT exige una ventana estrecha (2300–2600).

## PTT

- La principal es **PB6, digital e independiente** de la matriz y del ADC.
- El módem APRS tampoco usa el ADC. La antigua nota sobre conflicto entre teclas y APRS **no se confirma** con lo encontrado: el ADC solo atiende teclas y batería.

Requisitos:

1. Si la PTT está pulsada al encender, no se transmite hasta soltarla.
2. Soltar corta la TX por el camino más corto, sin pasar por la interfaz.
3. Una lectura dudosa del ADC nunca inicia TX.
4. Tiempo máximo de TX que ningún menú puede desactivar del todo.

## Batería (PA7) [B]

Divisor de 300 kΩ / 47 kΩ [A, F35]. Con 3,3 V de referencia sale alrededor de 0,1 V menos que con la fórmula de fábrica: ajustar con una medida real. Fórmula de fábrica: `décimas de voltio = ADC × 3 / 51 + 2`. Batería de 7,4 V nominales. Fábrica no usa los puntos de calibración para mostrarla. Cargador, en la [ficha 12](12-alimentacion-carga.md).

## Qué mejoraremos

- Curva real de Li-ion, compensando la caída en TX.
- Antirrebote por tiempo, con repetición y pulsación larga uniformes en toda la interfaz.
- **Teclas equivalentes a las de la app Android**: F, BCN, MSG, S.LIST y MAP.
