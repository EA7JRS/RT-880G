# Desmontajes y medidas de terceros

Resumen de tres vídeos del canal **ElectroBananas**, leídos por su **transcripción automática**, sin ver las imágenes: los marcados de los chips son los que dicta el autor. Una sola fuente: **[C]**, salvo que coincida con otra ficha.

| Vídeo | Equipo | Fecha |
|---|---|---|
| [EB016 · Desmontaje](https://www.youtube.com/watch?v=EuKgMcPL80U) | iRadio UV-98 Plus (= RT-880, sin GPS), placa UV98 V1 | 9-4-2025 |
| [EB017 · Potencia y armónicos](https://www.youtube.com/watch?v=kCP6jS-qYRo) | el mismo | 14-4-2025 |
| [EB023 · Desmontaje de la 880G](https://www.youtube.com/watch?v=f5VzWbUSkZo) | **RT-880G**, placa UV98 **V2**, abril de 2025 | 19-7-2025 |

## Potencia y segundo armónico

Medido con tinySA, a potencia alta y con un atenuador de 41 dB comprobado en un NanoVNA. Es el **firmware de fábrica de abril de 2025 en una 880 V1**: hay que repetirlo en la 880G.

| Banda | Frecuencia | Potencia | 2.º armónico | Lectura |
|---|---|---|---|---|
| 17 m | 18,1 MHz | 31,5 dBm · 1,4 W | −20,7 dBc | sucio |
| 15 m | 21 MHz | 32,6 dBm · 1,8 W | −22 dBc | sucio |
| 12 m | 24,9 MHz | 35,8 dBm · 3,8 W | −26,2 dBc | sucio |
| 11 m | 27 MHz | 34,4 dBm · 2,8 W | −32,2 dBc | — |
| 10 m | 28 MHz | 35,5 dBm · 3,5 W | −36,2 dBc | regular |
| **6 m** | 50 MHz | −19 dBm | **mayor que la fundamental** | no transmite: solo sale el armónico |
| **4 m** | 70 MHz | 37,2 dBm · 5,2 W | **−1,7 a −1,9 dBc** | **peligroso**: vatios en 140 MHz |
| **2 m** | 144 MHz | 39,6 dBm · 9,1 W | no se ve (suelo de −60) | **muy buena** |
| 1,25 m | 222 MHz | 21,5 dBm · 0,14 W | −36,6 dBc | sin ruta |
| **70 cm** | 420 MHz | 38 dBm · 6,3 W | **−28,9 dBc** | **insuficiente** |

### Consecuencias

1. **6 m y 4 m quedan bloqueados sin opción en el menú.** El armónico de 4 m cae cerca de la banda aérea; desde unos 59 a 68 MHz caería dentro.
2. **2 m es la banda buena**: el APRS en 144,800 MHz tiene la mejor base posible.
3. **70 cm es el punto débil.** Con 6,3 W, −28,9 dBc son unos 8 mW en 840 MHz. El autor midió a 420 MHz, fuera de nuestra banda: hay que repetirlo en 430, 435 y 440 MHz y a las tres potencias.
4. **El firmware no puede añadir un filtro.** Sí puede elegir la ruta correcta, no excitar el PA más de lo calibrado y limitar la potencia donde se mida mal. Si 70 cm no cumple en ninguna, hará falta un filtro paso bajo externo.
5. El límite legal de emisiones no esenciales está **por contrastar** con la norma aplicable. El autor usa −40 dBc como referencia de la FCC.

## Placa principal (EB016)

| Elemento | Dato | Contraste |
|---|---|---|
| MCU | AT32F423, 256 KB y 48 KB, 150 MHz | coincide con la ficha 01 |
| Radio | **dos BK4819** con **un cristal común** | refuerza BK4819 frente a BK4829 (ficha 02). Tener dos chips no prueba que el segundo tenga antena |
| Flash | 25Q32, 32 Mbit | coincide con la ficha 07 |
| Carga | IP2323 | nuevo |
| Potencia | **tres amplificadores**, hasta 11 W y de 1,8 a 600 MHz según la hoja que enseña; probablemente HF, VHF y UHF | coincide con las tres rutas de TX (ficha 03) |
| Antena | relé de HF | coincide con K200 |
| Conmutadores | BL1555 (analógico, dos posiciones) y otro doble de RF | nuevo |
| Pantalla | marcas A y B en la placa para montar LCD distintas | **puede haber más de un panel**: leer su identificación al arrancar |
| Refrigeración | tres almohadillas térmicas al chasis | si se desmonta, reponerlas antes de transmitir |

## Placa hija de la 880G (EB023)

Es una placa multifunción (SI4732, GPS, APRS y ANC). En la 880G es la **1.3**; en la 880 sin GPS, la 1.1.

| Elemento | Dato | Consecuencia |
|---|---|---|
| Módem APRS | CMX868 con su cristal, por un bus que el autor llama I²C | la hoja dice C-BUS: vale la hoja |
| GPS | **ATGM336H-5N-3x: GPS + BeiDou**, sin GLONASS | esperar `$GP`/`$GN` y `$BD`/`$GB` |
| VBAT del GPS (pin 6) | **0 V con la radio apagada**, medido | **siempre arranque en frío**, unos 35 s. No apagar el GPS entre posiciones |
| Antena GPS | activa | |
| ANC | zona sin montar | no hay cancelación de ruido por hardware |
| Alimentación | regulador de 3,3 V para el SI4732 | |

En la V2 aparecen una cinta apantallada y espumas a masa que no estaban en la V1: el autor lo interpreta como remedio al **ruido interno en recepción**. Refuerza la medida de ruido de pantalla de [CALIDAD](CALIDAD.md).

## Desmontaje

- La pantalla sale con clips; debajo hay una cinta delicada.
- Para sacar la placa principal hay que **desoldar** el cable de la antena V/U y la plaquita del botón de alarma.
- La placa hija queda a la vista al quitar la pantalla: basta para fotografiar GPS, CMX868 y cristal, **sin desoldar nada**.
