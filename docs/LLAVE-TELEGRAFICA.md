# Llave telegráfica externa: vertical o iámbica

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

Accesorio para el [conector lateral](CONECTOR-LATERAL.md). Etiquetas: [A] documento, [B] deducido, [H] hipótesis. **Diseño sobre el papel: ni montado, ni medido, ni programado en el firmware.** La emisión sigue cerrada.

## Lo que permite el conector

Una llave vertical necesita **una** línea; unas palas iámbicas, **dos**. Al procesador le llega del conector una segura:

| Contacto | ¿La lee el procesador? | ¿Sirve de llave? |
|---|---|---|
| 5, EXT-PTT | sí, PB6, con 10 kΩ a 3,3 V [A] | **sí** |
| 6, SELC | en la UV-98, por PB7; en la 880G ese pin abre el paso del audio del módem al transmisor [A] | **no**: además, cada raya callaría el altavoz interno y cambiaría de micrófono |
| 4, EXT-MIC+ | no: va al micrófono del BK4819 | no |
| 1, EXT-SPK+ | es una salida | no |

Por eso las palas necesitan un pequeño manipulador electrónico en el accesorio. Las dos llaves llegan a la radio igual: el contacto 5 a masa es portadora.

| Montaje | Quién hace puntos y rayas | Velocidad, peso y A / B | Recomendado |
|---|---|---|---|
| **A. Vertical** | la mano | — | **sí**, es lo primero que hay que probar |
| **B. Iámbica con manipulador en el accesorio** | el accesorio | en el accesorio | **sí** |
| C. Palas por el puerto serie del USB-C | la radio (`cwkeyer.c`) | en los ajustes de la radio | más adelante |

## A. Llave vertical

```
 Llave                                                Radio
 contacto ──[ferrita]──┬──[100 Ω]──┬───────────────── 5  EXT-PTT
                       │           │
                     [TVS]      [10 nF]
                       │           │
 palanca ──────────────┴───────────┴───────────────── 7  GND
```

- Por la llave pasan 0,33 mA (3,3 V y 10 kΩ): contactos limpios.
- Con 10 nF la línea tarda unos 0,1 ms en subir al soltar: no se nota ni a 30 palabras por minuto. No poner más de 100 nF.
- El **rebote** lo quita el firmware, no el condensador.
- TVS de 5 V o menos, de baja fuga, contra descargas al tocar la llave.

## B. Palas iámbicas con manipulador en el accesorio

```
 Palas                 Manipulador                    Radio
 punto  ──[1 kΩ]────── entrada, con pull-up
 raya   ──[1 kΩ]────── entrada, con pull-up
 común  ────────────── masa del manipulador
                       salida ──[1 kΩ]── LED ┐
                                             │ optoacoplador (PC817)
                                  colector ──┼──[100 Ω]── 5  EXT-PTT
                                  emisor   ──┴─────────── 7  GND
```

- Vale un manipulador comercial con salida de llave **positiva a masa**, o un microcontrolador. Un XIAO ESP32-S3 sirve, con la WiFi y el Bluetooth apagados.
- **Optoacoplador** mejor que transistor: separa la masa de las palas de la de la radio y ayuda con la radiofrecuencia. Un 2N7002 también funciona.
- **El conector no da alimentación**: pila o batería propia. No sacarla del contacto 4 ni del 5.
- La radio va en `Keyer: Straight`: recibe los elementos ya hechos. En iámbico los volvería a generar.
- Entre 10 y 30 ppm, iámbico A y B, peso 3,0: los mismos valores que ya usa la radio. Punto = 1200 / ppm ms (60 ms a 20 ppm).
- Si el accesorio se queda sin pila o se cuelga, la salida debe quedar **abierta**. Con el optoacoplador, sin corriente está abierta; el programa necesita además watchdog.

## Llave vertical y palas en el mismo accesorio

Dos conectores de 3,5 mm y una sola salida:

| Conector | Punta | Anillo | Manguito |
|---|---|---|---|
| Llave vertical (mono) | llave | — | masa |
| Palas (estéreo) | punto | raya | masa |
| Auriculares (opcional) | audio | audio | masa |

La vertical puede ir directa al contacto 5 (montaje A) en paralelo con la salida del manipulador: cualquiera de las dos lo lleva a masa. Así funciona aunque el manipulador no tenga pila.

**Una clavija mono en el conector de las palas** une raya y masa: saldrían rayas sin fin. El programa del manipulador debe tomar una pala cerrada al encender como llave vertical o avisar, y no emitir.

### El contacto 6: con auriculares o sin ellos

- **Sin auriculares: 6 sin conectar.** Siguen el altavoz y el micrófono de la radio.
- **Con auriculares: 6 a masa.** Calla el altavoz. Lo puede hacer el interruptor del propio conector al meter la clavija.
- Auriculares desde el contacto 1, con 100 Ω y 47 µF en serie: es salida de altavoz. Empezar con el volumen al mínimo.

## C. Palas por el USB-C (idea, sin decidir)

El puerto de programación es serie de 3,3 V a 115200 baudios. El accesorio mandaría el estado de cada pala y la radio usaría su manipulador, con sus ajustes. Ventaja: todo se ajusta en la radio. Inconvenientes: ocupa el puerto de carga y programación, **PA11 y PA12 no toleran 5 V**, hace falta un protocolo que suelte la llave si se corta el cable, y programarlo.

## Lo que hay que cambiar en el firmware

> **Aplazado para el futuro** (Manuel, 2026-12-30). Cuando se retome, primero `External key` en *Practice*, sin emitir.

Hoy, en CW, el manipulador son las dos laterales y la PTT solo avisa (`CW: KEY WITH SIDE 1 / 2`); en la radio, sin emisión, ni eso. **Con el firmware actual la llave no hace nada.** Hace falta:

1. **`External key`** en *Ajustes > CW*: `Off` (de fábrica) / `On`. Con `On` y en modo CW, el contacto 5 es la llave, siempre como vertical, sea cual sea `Keyer`. Las laterales siguen con `Keyer`.
2. **La PTT de la radio también manipula** con `On`: es la misma línea y no se pueden distinguir. Debe decirlo la ayuda del ajuste.
3. **Antirrebote**: el primer flanco vale en el acto; después, 5 ms sin escuchar cambios. La línea se lee cada milisegundo o por interrupción, no con el teclado.
4. **Llave cerrada al entrar en CW o al encender**: no hace nada hasta que se suelte una vez.
5. **Llave atascada**: portadora seguida como mucho 10 s (propuesta); se corta, avisa y espera a que se suelte. El TOT general no basta.
6. Lo demás, como está: semi break-in, tono local, *Practice*, flancos de 5 ms y los permisos de banda.

*Practice* con la llave (suena y no sale nada) se puede hacer **antes** de abrir la emisión. Falta resolver el tono local: sale por PA5, el mismo pin que ahora escucha el APRS; en CW no hay APRS, así que se puede cambiar de uso al cambiar de modo [H].

## Avisos

- **Encender la radio con la llave cerrada es encenderla con la PTT pulsada**: entra en el cargador y la pantalla queda sin arrancar. No estropea nada: apagar, abrir la llave y encender. Conectar la llave con la radio encendida, o comprobar que está abierta.
- **Con el firmware de fábrica**, u otro modo que emita, la llave es una PTT: transmite con el micrófono abierto. Quitarla antes de cambiar de firmware.
- **Radiofrecuencia**: ferrita en el cable junto a la radio y cable apantallado y corto. En el foro de Digirig, un cable de este conector se quedaba transmitiendo hasta ponerle ferritas.
- Primeras pruebas de emisión, solo con carga artificial y tras los pasos de [CAMINO-1.0](CAMINO-1.0.md).

## Comprobaciones, por orden

1. Las cuatro medidas del [conector](CONECTOR-LATERAL.md#cable-para-digirig-u-otra-interfaz-de-sonido).
2. Con el diagnóstico y la orden `K`, unir 5 y 7: debe decir `ptt=pulsada (no transmite)`, y `ptt=suelta` al separarlos. **Se puede hacer ya.**
3. La misma prueba con la llave montada, y luego con el manipulador.
4. Con el firmware preparado: *Practice*, 10, 20 y 30 ppm; el decodificador de otro equipo ha de leer lo mismo.
5. Llave atascada, clavija mono en las palas y accesorio sin pila: nunca portadora sin fin.

## Material

| Pieza | A | B |
|---|---|---|
| Clavija GP328 Plus de 6 contactos con cable (de un micro-altavoz barato) | 1 | 1 |
| Conector hembra de 3,5 mm | mono | estéreo, y mono si lleva la vertical |
| Resistencias | 100 Ω | 100 Ω, 3 de 1 kΩ |
| Condensador de 10 nF y TVS | 1 y 1 | 1 y 1 |
| Ferrita de pinza | 1 | 1 |
| Optoacoplador PC817 | — | 1 |
| Manipulador o microcontrolador, con su pila | — | 1 |

Comprobar los hilos con polímetro: los colores cambian de un fabricante a otro.
