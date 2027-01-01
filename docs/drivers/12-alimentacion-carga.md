# 12 · Alimentación y cargador

> **Falta saber qué cargador lleva la nuestra.** En una RT-880 se [sustituyó uno quemado](../DESMONTAJES.md) por un CS5090, elegido por el prefijo «CS» y la tensión; en una UV-98 se vio un IP2323. Aquí están las hojas de los dos candidatos: **CS5090E** (Chipstar, Rev. 1.0, mayo de 2019) e **IP2323** (Injoinic, V1.20, julio de 2024) [A].

**El esquema de la UV-98 V2 (F35) lleva un CS5090EA** (U900), con R903 de 1,5 kΩ en ICHG. No cuadra con la fórmula de la hoja del CS5090E (daría 6,7 A): el «EA» debe de ser otra variante. Apunta al CS5090, pero hay que verlo en la nuestra.

## La batería: RB-6D880

De la foto del anuncio de Radtel (aportada por Manuel, 2026-12-30), para RT-880 y RT-880G:

| Dato | Valor |
|---|---|
| Etiqueta | ion de litio, 7,4 V, **2400 mAh**, 17,76 Wh [A]. **Confirmada por Manuel** (2026-12-30) |
| Anuncio | pone 2000 mAh en el dibujo: errata, 7,4 V × 2,4 Ah sí da los 17,76 Wh |
| Celdas | dos en serie [B]: 8,4 V llena, como los cargadores de abajo |
| Contactos a la radio | tres: **−, T y +** [A] |
| Tamaño | unos 11,5 × 5,4 cm |

- **T será el sensor de temperatura (NTC)** [H]. En el esquema de la UV-98 V2 nadie lo lee: la entrada `VSEN` del cargador no tiene montadas sus resistencias (R902 y R904, «NC») y al procesador no llega [A]. **Cargando por USB-C, la radio no vigilaría la temperatura de la batería.** La base de carga tiene un contacto para él.
- 2400 mAh es la capacidad **nominal**; la que da de verdad, y la autonomía, se saben descargándola con medidor. El indicador del firmware va por tensión y no usa este dato.
- Cargar entera, desde vacía: unas 4 h en la base (650 mA) o 5 h por USB-C con un IP2323 (0,5 A), más el tramo final.

## La base de carga

Es como Manuel carga la batería, y la única vía que admite el manual de fábrica. De las fotos que aportó (2026-12-30):

| Dato | Valor |
|---|---|
| Entrada | 5 V, 2 A [A, etiqueta] |
| Salida | **8,7 V**, 650 mA [A, etiqueta] |
| Contactos | tres: −, otro en medio y +, en el mismo orden que la batería: el del medio será T [B] |
| Luz | roja, cargando; verde, terminado. El paso a verde con la carga completa, **confirmado por Manuel** (2026-12-30) |
| Avisos | solo para ion de litio; **la radio, apagada durante la carga** |

- **Medido por Manuel (2027-01-01): 8,65 V en los contactos de la base y 8,40 V en la batería recién cargada.** Son 4,20 V por celda: **la base no carga de más**. Los 8,7 V de la etiqueta son la tensión de la base en vacío, no la de fin de carga. La duda queda cerrada. (Con qué medidor y si los 8,65 V se tomaron con la base sin batería, sin anotar.)
- El indicador del firmware da el 100 % a 8,4 V, y con esa batería DIAG dice **8,4 V y 100 %**: la lectura de la radio (`placa_bateria_dv`) coincide con el medidor en el tope. La curva al descargar, por medir: [tabla para rellenar](../pruebas/BATERIA.md).
- Que la base tenga el contacto T no prueba que lo use.
- **El firmware no puede saber que está en la base.** PA10 solo mira el cargador interno, el del USB-C. El bloqueo de TX al cargar **no cubre la base**: por eso la radio va apagada.
- La base es un convertidor conmutado: puede meter ruido en onda media y corta aunque la radio no esté en ella [H].

## Cómo distinguirlos

| | CS5090E | IP2323 |
|---|---|---|
| Corriente de carga | hasta 1,5 A, según resistencia | **0,5 A** |
| Conmutación | **500 kHz** | **400 kHz** |
| Tiempo máximo de carga | 20 h | **no tiene** |
| Fin de carga | 8,36 a 8,44 V | 8,35 a 8,50 V |
| Sensor de temperatura de la batería | admite uno | **no tiene** |
| Entrada mínima | 3,5 V | 4,5 V |
| Luz sin batería | según hoja | parpadea |

- **Sin abrir la radio:** un medidor USB. Si no pasa de unos 0,9 A a la entrada, apunta al IP2323 (0,5 A a 8 V son unos 0,86 A a 5 V). Por encima, al CS5090E.
- O por el ruido: rayas cada 400 o cada 500 kHz en onda corta con el cargador puesto [H].
- Con el chip a la vista basta leer la marca.

## IP2323

| Parámetro | Valor |
|---|---|
| Entrada | 4,5 a 5,5 V; corta por encima de 6 V. Máximo absoluto, 20 V |
| Fin de carga | 8,4 V (8,35 a 8,50) |
| Vuelve a cargar | al bajar unos 0,2 V |
| Carga lenta | por debajo de 6 V, 75 mA |
| Termina | entre 50 y 150 mA, y comprueba que la batería pase de unos 8,3 V |
| Protección térmica | corta a 135 °C |
| Consumo sin cable | 1 a 2 µA |

- Con un cable o cargador flojo baja la corriente él solo: carga más lento, sin fallo.
- La patilla de luz está **alta al cargar**, apagada al terminar y parpadea por sobretensión, exceso de temperatura o falta de batería.
- Con la radio encendida gastando más de unos 150 mA puede **no terminar nunca**, y al no tener tiempo máximo mantendría la batería a 8,4 V sin límite. Refuerza lo de cargar apagada.

## CS5090E

Elevador de 5 V a dos celdas en serie, con el transistor de potencia dentro. El MCU no lo gobierna.

| Parámetro | Valor |
|---|---|
| Entrada | 3,5 a 6 V; se corta por encima de 6 V. Máximo absoluto, 20 V |
| Fin de carga | **8,40 V** (8,36 a 8,44) |
| Vuelve a cargar | al bajar unos 0,2 V |
| Corriente | 10 000 / R: 1 A con 10 kΩ; máximo, 1,5 A |
| Carga lenta | por debajo de 5,6 V, a la décima parte |
| Termina | cuando la corriente baja a 100 mA |
| Tiempo máximo | 12 h en carga lenta y 20 h en el resto |
| Protección térmica | reduce hacia 115 °C y corta a 140 °C |
| Conmutación | **500 kHz** |
| Temperatura de batería | admite sensor (NTC); en el esquema de la UV-98 V2 no está conectado |

El indicador `STAT` luce fijo al cargar, se apaga al terminar y parpadea a 1,6 Hz ante un fallo.

## Consecuencias

1. **Cargar con la radio apagada.** La hoja no describe ningún reparto entre batería y equipo. Si la radio gasta 100 mA o más, el cargador puede no ver nunca el final y acabar en fallo por tiempo.
2. **Transmitir mientras carga**: la hoja ni lo prohíbe ni explica el [caso de cargador quemado](../DESMONTAJES.md). Sus protecciones son de entrada, salida y temperatura, y al transmitir la batería cae de golpe con el cargador al máximo. Sigue siendo motivo suficiente para **bloquear la TX**.
3. **PA10 no es de fiar todavía.** Si estuviera unida a `STAT`, con la batería llena diría «sin cargador» aunque el cable siga puesto, y en fallo parpadearía. **Resuelto con el esquema (F35) [A]: mira `STAT`**, por D501 y con R522 (10 kΩ) a 3,3 V. En bajo, cargando; con la batería llena no distingue si el cable sigue puesto. Sirve para bloquear la TX **mientras carga**.
4. **Ruido en recepción.** 400 o 500 kHz tienen armónicos en toda la onda media y corta: afecta sobre todo a onda media y corta. Las medidas de sensibilidad se hacen **sin cargador**.
5. **Referencia para la batería.** Al terminar la carga por USB-C hay unos 8,40 V (± 0,5 % con el CS5090E, hasta +1,2 % con el IP2323): sirve para ajustar la lectura de PA7 sin polímetro, recién acabada y con la radio en reposo.
