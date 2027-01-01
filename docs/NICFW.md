# nicFW880: qué aprendemos

[nicFW880](https://www.patreon.com/c/nicsure) es el firmware alternativo más usado de esta radio. Es **propietario**: no hay código que reutilizar ni lo intentamos. Lo que sí es público es su [manual](https://github.com/rampa069/nicfw880-manual) (rampa069, CC BY-SA 4.0, commit `997e3e4`, hasta la versión 5.09.02), compilado a partir de los avisos de su autor, nicsure.

Aquí solo hay hechos resumidos con palabras propias. Confianza **[C]**: vienen de quien ha hecho funcionar un firmware en esta radio, pero no los hemos comprobado.

## Compatibilidad y carga

- Declara probadas la **RT-880, la RT-880G y la UV-98 Plus con número de serie mayor de 300**. No da soporte a las anteriores.
- Según le dijo Radtel, las de serie **menor de 300 solo cambian en la carga**: hay que elegir «UV-98» como modelo, es decir, otra constante en la suma ([ficha 11](drivers/11-arranque-carga.md)).
- Las primeras UV-98 tienen otra luz de pantalla: se quedan **en blanco** al cargar, en lugar de en negro.
- El cable puede colgarse por la radiofrecuencia propia al transmitir. No es un fallo del firmware: ferrita, antena lejos o carga artificial.

> nicFW **escribe en la flash externa**, donde guarda sus canales y ajustes, y su SSB exige restaurarla con su programa. Si alguna vez lo pruebas, haz antes la [copia de seguridad](COPIA.md).

Su autor publica también [copias de fábrica de la flash externa](https://www.patreon.com/nicsure/posts/rt-880-g-uv98-rt-141763099) de sus radios. **No sustituyen a la tuya**: [por qué](COPIA.md).

## Hechos del hardware

| Hecho | Consecuencia para nosotros |
|---|---|
| El receptor de esta radio se asienta más despacio que el de otras con BK4819. Su espera tras cambiar de frecuencia es de **1500 µs**, y por debajo deja de detectar | Punto de partida del escaneo rápido. fagci usa 1 ms: se medirá |
| Alternar HF y VHF/UHF hace **sonar y desgasta el relé** | Escaneo y multiescucha no lo mueven: manda la banda activa y se salta el resto |
| El **GPS mete ruido** en el audio de TX y también en recepción | Opción de callarlo en TX, RX o ambos. Choca con que cada apagado cuesta un arranque en frío ([ficha 08](drivers/08-gps.md)): hay que medir cuánto molesta |
| Leer la señal del SI4732 añade ruido | Coincide con fagci: lectura espaciada y desactivable |
| Usuarios con **pulsaciones fantasma de S1** | Las laterales van por ADC (PC2): antirrebote, dos lecturas iguales y ventana estrecha. Ninguna lectura dudosa inicia TX |
| El amplificador consume en reposo; lo apaga a los 10 s | Igual, cuidando el chasquido al encender |
| Basta **una** corrección de cristal; la de cada 50 MHz solo tapa una mala calibración | Una única corrección en ppm |
| Batería: 8,4 V llena y 6,0 V vacía | Aviso y corte por encima de 6,0 V |

### El segundo BK4819 parece ser el transmisor de banda cruzada [H]

El repetidor cruzado de nicFW retransmite por una banda lo que recibe en la otra. Eso pide un chip recibiendo y otro transmitiendo, y encaja con el esquema V2 [B]: el chip B no tiene antena de recepción, pero su **entrada de micrófono está unida a la salida de audio del chip A**.

De ahí dos cuidados: B **puede emitir**, así que se apaga y se comprueba igual que A (el diagnóstico ya lo hace), y PC4 no se cambia sin tener B apagado.

## Decisiones de diseño

### Tomamos la idea

- **Escritura diferida** en la flash, con aviso en pantalla mientras haya cambios pendientes. Nosotros añadimos registros con CRC, para que apagar antes de tiempo no corrompa nada.
- VFO fijo para APRS, silenciado y con su propio filtro, sin bloquear las teclas laterales.
- Squelch con ruido y señal por separado, histéresis en ambos y cierre inmediato con ruido alto.
- Micrófono callado mientras se envía APRS dentro de una transmisión de voz.
- Atenuación de la pantalla por tiempo, elección de qué la despierta y modo día / noche.
- Espectro que **no** pretende ser escáner: para escuchar tiene que parar de barrer.
- Exclusión de frecuencias en el escaneo, conservada al apagar.
- Tecla larga configurable y un menú con todas las funciones.
- KISS por el cable: hecho en la 0.0.6 ([KISS](KISS.md)); emitir lo que manda el PC, cuando se abra la emisión.

### Lo hacemos distinto

| nicFW | Nosotros | Motivo |
|---|---|---|
| Baliza cada 10 s como mínimo y opción de emitir aunque se esté recibiendo | Las reglas comunes de `aprs-core` y **siempre con canal libre** | Normas iguales en todos los equipos, sin saturar el canal |
| SSID de 0 a 7 | 0 a 15 | AX.25 |
| Camino genérico de Mic-E: lo retiró porque los digipeaters no lo reconocían | Camino AX.25 normal desde el principio | Mismo resultado, sin el tropiezo |
| Al actualizar, los ajustes nuevos pueden tomar **valores al azar** si no se restablece | Formato con versión, valores por defecto y conversión | Un «2» pasó de 2 minutos a 2 segundos |
| *Scrambler* de voz | No | Ya descartado |
| AM en transmisión, experimental | No | Emisión imperfecta |
| Control remoto con PTT desde el PC | Solo pantalla y teclas, **sin PTT**, hasta decidirlo | Un cable no debe abrir la transmisión |
| Banda cruzada con una pulsación larga | Apagada de serie, con aviso, identificación y límite de tiempo | Es una estación automática |

### Fallos ajenos que ya son pruebas nuestras

- Localizador y navegación con **longitud negativa**. En España casi toda es negativa: ya está cubierto por los vectores de `geo_locator`.
- Indicativo de 6 caracteres con SSID de 2 cifras, que perdía una letra.
- Minutos mal calculados en balizas recibidas.
- Número de elemento fuera de rango que escribía donde no debía en la flash.

Las tres últimas se añadirán como pruebas cuando exista ese código.

## Protocolo de control remoto

Documentado en su manual: 38400 baudios, cambio de velocidad con `AA 70`, inicio con `AA 51` y un latido por segundo. La radio no envía la imagen, sino órdenes de «texto» y «rectángulo», lo que cabe en un puerto lento. **Es buena idea para el nuestro**; el formato lo definirá el ecosistema, no este.
