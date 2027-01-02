# Cambios

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

## 0.0.6 (preliminar, sin publicar)

Notas y pruebas: [`docs/releases/v0.0.6.md`](docs/releases/v0.0.6.md). La primera versión pública será la 1.0.0 ([notas en preparación](docs/releases/v1.0.0.md)).

- **La AM suena.** En la radio (2027-01-01) no daba ni soplido: el programa escribía `0x7E` = `0xB02E` en el BK4819, lo releía para comprobarlo y el chip devuelve `0xB7EE`; la sintonía se daba por fallida y se apagaba el receptor. Ya no se apaga por una relectura, de `0x7E` solo se comparan los bits que mandan, y la emulación devuelve lo mismo que el chip. Probado por Manuel en 113,000 y 125,7 MHz.
- **Audio de AM, 8 dB más alto** (`0x48` = `0xB3AC`): salía a un tercio del de la FM. Probado por Manuel el 2027-01-01: las estaciones aeronáuticas se oyen bien.
- La traza dice por qué no hay receptor (`norx … why n`) y qué registro no devuelve lo escrito (`reg`). Una sintonía fallida se reintenta cada medio segundo, no en cada vuelta: sin eso, el puerto serie acababa dando basura.
- **Cada trama APRS, por el cable**: estación, forma (AX.25, FX.25, IL2P), entera o corregida, nivel, distancia y digipeater (`radio/src/oidas.c`). `tools/aprs_oidas.py` las cuenta, para pruebas de sensibilidad y alcance. La línea, probada en la radio (EA7JRS-7, FX.25).
- **5,6 KB de RAM más** ([estudio](docs/ESTUDIO-MEMORIA.md), fases R1 a R3): los decodificadores de DSC y SAME comparten la zona que ya se turnaban APRS, VOR y SINAD, y la pila mínima baja a 4 KB. La radio dice por el cable la pila que usa (`stack`): 1,4 KB de 11,8 decodificando APRS.
- **SCOPE, fuera** (decisión de Manuel, 2027-01-01): en la radio no llegó a barrer. 4,1 KB de flash más. La tecla `#` de la cuarta página del menú F queda libre.
- ***AM filter* > *Test*** (siete recetas de AM seguidas) entró y salió en esta versión: en la radio dejaba el chip sin sintonizar, sin causa encontrada, y ya no hacía falta.
- **Clave de firma de EA7JRS** en [`keys/`](keys/README.md), probada en su Windows. `tools/firmar_release.py` firma desde Windows y sustituye a `firmar_release.sh`; comprueba antes todos los archivos.
- **[AVISOS](AVISOS.md)** de terceros en un solo archivo; las releases lo adjuntan con la licencia. [CONFORMIDAD](docs/normas/CONFORMIDAD.md): qué documentación hace falta según el uso. Los VOR de España citan a ENAIRE como fuente.
- **TNC KISS por el cable** ([KISS](docs/KISS.md)): *Settings > System > Cable* > *KISS TNC*, a 115200 Bd, para PinPoint APRS, APRSIS32, YAAC, Xastir o aprx. Las tramas oídas van al programa (también las de FX.25 e IL2P, una vez cada una); las del programa se recogen enteras con sus órdenes (TXDELAY, P, SlotTime…) y **no se emiten** mientras la emisión esté cerrada: `KISS: TX LOCKED`. Lo que llega del PC entra por DMA a un anillo, sin interrupciones. El ajuste va en un byte de relleno: lo guardado sigue valiendo. Sin probar en la radio.
- **MDC-1200** ([MDC1200](docs/MDC1200.md)): la emisora lee en FM de voz la ráfaga de identificación de Motorola y enseña `MDC 6513 PTT start`; por el cable, una línea `mdc`. Cada operación, con su nombre, los mismos de WAVE-X+. Lo recibido solo se muestra. `tools/mdc1200.py` hace lo mismo con un WAV. El formato, comprobado por el CRC y la paridad en cuatro grabaciones reales. Sin probar en la radio.
- **AllStarLink desde el teclado** (menú F, *SYSTEM*, `#`): compone las órdenes DTMF de un nodo (`*3` / `*2` / `*1` y el nodo, `*70`, `*81`, `*71`) con las reglas de WAVE-X+ (`asl.h`, la misma copia) y recuerda los últimos nodos hasta apagar. **No emite**: con la emisión cerrada enseña lo que se mandaría.
- **Canales de 8,33 kHz de la banda aérea** (`emisora/src/canal_aire.h`): se teclea el canal (132.010) y la radio sintoniza su frecuencia (132,0083), que enseña debajo. Hasta ahora sintonizaba lo tecleado, entre 1,7 y 5 kHz fuera. Filtro estrecho en esos canales y ancho en los de 25 kHz, sin tocar el menú (*AM filter* > *Auto*, antes *Wide*). *Step* nuevo de *8.33 kHz*, de canal en canal. Sin probar en la radio.
- **La hora de la radio comercial** (RDS): pone el reloj cuando el GPS no ha dado ninguna, con las reglas de WAVE-X+ (el GPS manda siempre, y las balizas siguen queriendo su hora). La barra la enseña en ámbar y DISP > reloj dice `TIME SOURCE RDS`. Por el cable, `clock: GPS` o `clock: RDS` cada vez que cambia. Sin probar en la radio.
- La declinación magnética, contrastada con la que publica ENAIRE en la AIP (GEN 2.8): 0,12° de diferencia como mucho en 12 aeródromos, de A Coruña a La Palma.
- **SINAD, con las normas delante** ([MEDIDA-SINAD](docs/MEDIDA-SINAD.md)): qué normas de la ETSI lo usan, con su criterio y su límite (+6 dBµV de f.e.m., que son −107 dBm). El medidor del PC cumple el filtro del ETR 027 y su prueba lo comprueba.
- **Plan de bandas de 2 m al día con WAVE-X+ 2.1.53** (Manuel, 2027-01-02): el segmento digital 144,8125–144,950 admite voz digital (los canales de pasarela DV de la IARU Región 1); 144,800 sigue solo para datos. La RT-880G no emite voz digital; la copia (`core/wavexplus`) va al día para que las reglas sean las mismas.
- **Voz en FM con Voice Alert en 144,800** (Manuel, 2027-01-02: en la DM-32 no dejaba): con *Voice Alert* encendido, la FM de voz cuenta como permitida en la frecuencia de APRS (144,800; 144,390 en la Región 2), con la misma regla que WAVE-X+ (`bandplan_voice_alert`; `tx_permiso_voz`). El pie de la pantalla deja de decir que no es su tramo. La emisora sigue sin transmitir.
- [Ficha del CMX868](docs/drivers/05-cmx868.md): sus tonos (DTMF en emisión y recepción, llamada selectiva de 5 tonos) y el modo de reposo, anotados para después de la 1.0.
- **Pruebas en la radio del 2 de enero** ([notas](docs/releases/v0.0.6.md#probado-en-la-radio-2027-01-02-con-la-006-dev021c3e2)): hora por RDS, canales de 8,33 kHz, ALLSTAR, memoria compartida, tono de socorro, APRS en AX.25 / FX.25 / IL2P, MDC-1200, USB / CW y DIAG, correctos. KISS: la radio saca las tramas; falta PinPoint. Las dos tomas de antena, al laboratorio. Sin cambios de programa.
- **Batería y base de carga medidas**: 8,65 V en la base, 8,40 V recién cargada, y DIAG dice 8,4 V y 100 %. La base no carga de más. [Tabla para la curva de descarga](docs/pruebas/BATERIA.md).

## 0.0.5 (preliminar, sin publicar; 2026-12-31)

Notas y pruebas: [`docs/releases/v0.0.5.md`](docs/releases/v0.0.5.md). La primera versión pública será la 1.0.0 ([notas en preparación](docs/releases/v1.0.0.md)).

- **Recibe AM, USB, LSB y CW de 28 MHz arriba** por el BK4819 (`radio/src/lineal.c`), con la receta de WAVE-X+: banda aérea en AM, y banda lateral y telegrafía en 10 m, 6 m, 2 m y 70 cm. Control de ganancia propio y silenciador para cada modo. **Sin probar en la radio.** Hasta ahora esos modos se podían elegir, pero la radio se quedaba muda.
- **La radio FM comercial vuelve a sonar.** Se quedaba en picotazos: el altavoz se callaba en cada vuelta del programa. La emulación comprueba ahora que suena sin cortes.
- **Paso fino propio para USB, LSB y CW**: 100 Hz de fábrica, desde 10 Hz, aparte del de FM. La pantalla enseña las decenas de Hz, y al afinar ya no hay corte de audio ni se reinicia la ganancia.
- La pantalla dice `ANT 2` cuando se recibe por la segunda toma (radio comercial y onda corta).
- **Pantalla más legible**: los textos secundarios pasan de 12 a 15 puntos donde caben, los grises tienen más contraste (tema oscuro y claro) y los bordes de las letras se mezclan en luz (`emisora/gui/gamma.h`), así que la letra clara ya no sale más fina de lo que es.
- **RDS de la radio FM comercial**: nombre, texto, tipo, tráfico y otras redes (EON). La pantalla estaba hecha, pero el programa de la radio no se lo pedía al SI4732. Las piezas de EON que llegan limpias valen a la primera: las emisoras las mandan por turno y pedirlas dos veces seguidas no daba nada.
- **Identificación de VOR e ILS** (Morse de 1020 Hz) por el audio de AM, aunque el silenciador esté cerrado. Comparte RAM con el decodificador de APRS (`radio/radio.ld`). El radial no: pide audio hasta 10 kHz, que aquí no llega.
- **AM: el silenciador abre con señales más flojas**, con el margen de WAVE-X+ (usaba el de FM).
- **Tabla de ganancia de AM, USB, LSB y CW corregida**: la de WAVE-X+ se equivocaba hasta en 6 dB en este chip, y con señales medianas bajaba la primera etapa del receptor antes que las demás. Cambia el S-meter en esos modos (hasta 6 dB).
- La traza dice por qué ha arrancado la radio (encendida, reinicio o perro guardián).
- **Pantalla DIAG** (menú F, SISTEMA): receptor, señal, ruido, *glitch*, SNR, ganancia, canal vacío, silenciador, batería, reloj, GPS, guardado, pila y arranque, sin cable. Es el *Radio check* de WAVE-X+.
- **Medidor de SINAD en la emisora**: con DIAG abierta en FM y un generador con un tono de 1 kHz. Es el de WAVE-X+, con el reloj corregido con el GPS.
- **La traza por el cable es la misma línea que la de WAVE-X+**: `am 125.000000 dBm -67 noise 17 glitch 0 snr 20 quiet 0 gain -34 sq 4 open`.
- **`tools/traza.py`**: lee la RT-880G y la DM-32 a la vez, guarda la traza, separa tramos con notas y hace el resumen. El mismo archivo en los dos repositorios.
- **`tools/barrido.py`**: barrido de nivel automático con un tinySA Ultra de generador: corrección del dBm, apertura del silenciador y sensibilidad por SINAD de la RT-880G y la DM-32. Probado solo con un tinySA simulado.
- Copias de WAVE-X+ al día (2.1.39): decodificador de CW a baja velocidad, EON y SINAD.
- El cable dice el modo en la traza (`am`, `usb`, `lsb`, `cw`) y la ganancia, y siempre la primera medida del reloj con el GPS, también si no hay nada que corregir.
- **La traza dice cuánto audio sale del receptor** (`af`, eficaz, en cuentas del ADC de PA5), con el altavoz abierto o cerrado: en AM separa «no llega señal» de «llega y no se oye». `traza.py` lo resume como `audio`.
- ***AM filter* > *Factory***: la AM con la receta de la 1.16 (filtro de la FM de 25 kHz, ganancia automática del chip debajo de la nuestra, AFC y desénfasis), para compararla en la radio con la nuestra, que es la de WAVE-X+. De pruebas.
- **Repaso del código (31 de diciembre):** analizador estático de GCC en todo lo nuestro, y «el martillo» (`emisora/test/martillo.c`, ya en `make test`): golpes al azar a toda la emisora con vigilancia de memoria, también con la emisión abierta en el PC. más de 8 millones de vueltas sin un fallo. Un caso sin proteger, corregido: abrir un ajuste con la lista vacía.

## 0.0.4 (preliminar, sin publicar)

**Probada en la radio el 2026-12-30.**

Corrección tras las pruebas de la 0.0.3 en la radio. Notas y pruebas que quedan: [`docs/releases/v0.0.4.md`](docs/releases/v0.0.4.md).

- **Tarjeta emergente de APRS** (*Pop-up card*): de fábrica en 5 s (antes, *Off*); un mensaje enciende además la pantalla; y una baliza repetida por un digipeater ya no vuelve a salir como `NEW STATION`.
- **About y el menú F dicen la versión de verdad**: ponían siempre `0.1.0-dev`. En los créditos, WAVE-X+ con su nombre. El cable la repite a los 10 s, junto con si se guarda en la flash y si hay GPS: si el puerto aparece tarde, lo del arranque se pierde.
- `rt880_diag.py escucha` espera al puerto si no está o si el CH340 se suelta, en vez de acabar con un error de Python.
- Manual: cómo distinguir una pantalla apagada (destello verde cada 2 s) del modo de carga (verde fijo).

## 0.0.3 (preliminar, sin publicar)

**Probada en la radio el 2026-12-30** (compilación `07d50ab`): pantalla, guardado en la flash, reposo, audio plano y APRS ([COMPROBACIONES](docs/COMPROBACIONES.md)).

Notas y orden de pruebas: [`docs/releases/v0.0.3.md`](docs/releases/v0.0.3.md).

**La emisora escribe en la flash por primera vez**: copia de seguridad antes de cargarla.

- **Conector lateral de accesorios** documentado con el esquema: contactos, qué hace el de detección y cable para Digirig ([CONECTOR-LATERAL](docs/CONECTOR-LATERAL.md)).
- Batería RB-6D880 en la ficha 12: 7,4 V, 2400 mAh según la etiqueta, y contacto T que la placa no parece leer. Base de carga: su etiqueta pone 8,7 V, por medir.
- **Llave telegráfica externa**, vertical o iámbica: diseño del accesorio y lo que falta en el firmware ([LLAVE-TELEGRAFICA](docs/LLAVE-TELEGRAFICA.md)). Solo documentación.
- **APRS 1200 con el audio plano del BK4819** (`0x2B` = `0xC700`: sin paso alto, paso bajo ni desénfasis de recepción; en FM de voz, `0xC000`). La placa ya tiene su desénfasis y con el del chip iban dos. En la simulación, más tramas con señal débil e igual con señal buena ([ficha 10](docs/drivers/10-audio-dsp.md)). Diagnóstico: órdenes `N0` / `N1` y `rt880_diag.py plano`, que lo mide en la radio con el soplido, sin generador. Sin probar en la radio.
- **Fichas 02, 03, 10 y 12 contrastadas con el esquema V2 y el manual de registros del BK4819.** Lo que escribe el firmware cuadra; el orden de bits de `0x33` del manual es el contrario al de la placa. Por qué HF sale sucia (un solo filtro para 18–32 MHz), el paso bajo que recorta el audio de PA5, y que PA10 mira la salida de estado del cargador.
- **Límite de espurias de aficionado en el firmware** (`emisora/src/espurias.c`, apéndice 3 del Reglamento de la UIT: 43 + 10·log P o 50 dB bajo 30 MHz, o 70 dBc desde 30) y cuánto filtro hace falta con una medida. **Con las medidas de fábrica, 17, 15, 12 y 10 m y 70 cm necesitan un filtro paso bajo externo** (13 a 29 dB más): tabla y filtros en [ESPURIAS](docs/normas/ESPURIAS.md).
- **CB-27 contrastada con el texto completo de EN 300 433 V2.1.1** ([CB27](docs/CB27.md)): límites de espurias de las tablas 2 a 4 y 6 en el firmware (`cb_espuria_ddbm`, `cb_armonico_ddbc`), y los requisitos de PTT, mandos, entradas, canales de prueba y condiciones extremas. Hallazgo: el 2.º y el 4.º armónico caen en radiodifusión (−54 dBm, 90 dB bajo 4 W) y la radio da −32 dBc en 27 MHz: **sin un filtro paso bajo externo la CB no puede ser conforme**.
- **Reloj del procesador afinado con el GPS** (`radio/src/afina.h`): cada 60 s, las ráfagas de NMEA de cada segundo miden el error del HICK y `HICKTRIM` (0,25 % por paso) lo corrige; de ±2 % a unos ±0,15 %. Afina el audio de 12 kHz de PA5, el puerto serie y los tiempos. Probado en el PC con errores de ±2 %, retrasos y ráfagas perdidas (`test_afina`).
- **La emisora guarda sus ajustes, el VFO y los mensajes en la flash.** Antes de escribir, protege la calibración con el propio chip (registro 1 = `0x68`, volátil, de `0x000000` a `0x001FFF`) tras comprobar con `0x44` en nuestro último sector que la protección bloquea; solo con Winbond y con la batería por encima de 7,0 V. La placa corta además cualquier programar o borrar fuera de nuestras zonas. Probado con el chip simulado (`test_nor`, protección incluida) y en la emulación: guarda, sobrevive al apagado y con la batería baja no escribe nada.
- **Memorias de APRS en onda corta** (`radio/src/main.c`): 30, 40, 20, 17, 15 y 12 m como memorias de fábrica (modo APRS, 300 bd en USB). **Aún no reciben en la radio**: por debajo de 28 MHz falta la banda lateral del SI4732. Frecuencias de dial del plan canónico del ecosistema (`aprs-core` `docs/HF_APRS.md`): 30 m 10,1476 (principal), 40 m 7,0476, 20 m 14,0996 (= 14,103 LSB); 17-12 m experimentales. Tonos 1600/1800.

- **Pantalla por el SPI3 por hardware y DMA** (`radio/src/placa.c`): 30 MHz en modo 0, AF6 como fábrica, los puntos en tramas de 16 bits por el canal 2 del DMA1. Unas 3,5 veces más rápida que los bits a mano; la misma imagen en la emulación, que ahora modela el SPI3 y el DMA. `-DPANTALLA_SPI=0` vuelve a los bits a mano.
- **Pantalla en reposo con la luz apagada** (`radio/src/reposo.h`, hoja del ST7789VW): SLPIN para su convertidor y su oscilador y no se le manda nada por el SPI; al encenderla, SLPOUT y la imagen al día. Menos ruido en el receptor y menos consumo. Probado en el PC (`test_reposo`) y en la emulación.
- Contrastada la **hoja de erratas ES0010 2.0.6** del AT32F423 (ficha 01): ninguna de las 16 afecta a lo que usa la emisora; tras tocar `HICK_TO_SCLK` y `HICKDIV`, `ISB`, como pide la errata 1.9.1. PC13 (DC de la pantalla) queda vigilado por la 1.1.1.
- HARDWARE, índice de las fichas, README y manuales al día con los documentos del fabricante: ST7789VW, W25Q32JV-IQ en la radio, PA5 medido, 120 MHz como máximo con la LDO en 1,2 V.
- Fichas 01 y 06 contrastadas con la hoja de datos 2.03 y el manual de referencia 2.04 del AT32F423 y con la hoja del ST7789VW: la configuración de reloj, flash, ADC, DMA y TMR3 de la emisora cuadra (120 MHz es el máximo con la LDO en 1,2 V), el HICK se puede afinar con el GPS en pasos de 0,25 %, y la pantalla arranca con `0x3A` = `0x55` como pide la hoja (antes `0x05`).
- **Manual de usuario** completo en español e inglés: [`docs/manual/`](docs/manual/MANUAL-ES.md), de la copia de seguridad y la carga a la recepción, APRS, ajustes, calibración y problemas.
- **CB-27 preparada para EN 300 433** (`emisora/src/cb27.c`): los 40 canales CEPT, FM, AM y banda lateral con 4 W y 12 W de cresta, desviación de ±2 kHz, error de 0,6 kHz. La emisión en la CB sigue cerrada (`CB: RX ONLY`) hasta la conformidad del equipo modificado ([CB27](docs/CB27.md)).
- Telegrafía en **17, 15 y 12 m**, en los tramos de la IARU, como `TX UNTESTED` hasta medir los armónicos. Banda de 12 m en la lista.

## 0.0.2 (preliminar, sin publicar)

La primera versión pública será la 1.0.0: [CAMINO-1.0](docs/CAMINO-1.0.md).

Primera con la **emisora en la radio** (solo recepción), además del diagnóstico y la portadora de calibración. Notas: [`docs/releases/v0.0.2.md`](docs/releases/v0.0.2.md).

- **Instalador web: carga el firmware** por el cargador de arranque de Radtel, como `rt880_carga.py` (mismas tramas), con la suma averiguada sola (`0x52` o `0` en UV-98 y series menores de 300), revisión de la imagen, `SHA256SUMS` y firma Ed25519 comprobadas en la página, y modelo RT-880G / RT-880 sin GPS. Probado contra un cargador simulado.
- Emisora: a los 10 s dice por el cable si hay GPS (`GPS: no contesta` en una RT-880 sin GPS). La emulación lo prueba con y sin GPS.
- `CI`: `make -C radio test` crea también `build/log` y `build/diag` (fallaba tras el silenciador nuevo).
- La release adjunta también la emisora (`rt880g-radio`) y la portadora (`rt880g-portadora`), probadas en la emulación.
- Calibración del cristal: firmware aparte `rt880g-portadora.bin` (portadora sin modular con el amplificador apagado, `0x36` = `0x0080`, solo 144–146 y 430–440 MHz, 30 s como mucho; excepción a la TX cerrada aprobada por Manuel el 2026-12-30), `rt880_diag.py ppm` y *Ajustes > RADIO > Freq trim* (±5,0 ppm en décimas) en la emisora. Procedimiento en `docs/CALIBRACION-CRISTAL.md`.
- Emisora en la RT-880G: **recibe APRS de 1200 bd** con el decodificador de siete decisores. El audio del receptor (PA5) entra por DMA a 12 kHz (`radio/src/audio.c`: TMR3, ADC1 y DMA1 en anillo); las laterales y la batería se leen con el grupo *preempt* del ADC. Para dejarle RAM, fuera el DSC de onda media y corta y la identificación de VOR, que aún no tienen audio en esta radio, y la pila mínima de la emisora pasa a 6 KB. La emulación pasa una baliza por el DMA simulado y la decodifica. Sin probar en la radio.
- Ficha de la flash: es un **W25Q32JV-IQ**; tiempos, registros y protección según su hoja rev. I (2021).
- Avisos de recepción APRS al estilo Yaesu, ya en la emisora desde antes y sin documentar en los cambios: **Favourite ringer**, **Range ringer**, **Voice Alert** (subtono por región IARU: R1 136,5 Hz, R2 100,0 Hz, R3 a elegir) y **Pop-up card** (tarjeta emergente coloreada por clase). Ver [MANEJO](docs/MANEJO.md#avisos-de-lo-que-se-oye). Sin probar en la radio.
- `radio/Makefile` sigue las cabeceras (`-MMD`): tras cambiar de rama, un objeto viejo con otro `ajustes_t` dejaba la emisora rota.

- Silenciador de FM con la lógica de WAVE-X+ (`radio/src/silen.c`): abre por el ruido del BK4819 (umbral 52 a 22 en los niveles 1 a 9, medido con el LBE-1420), se mantiene con margen, una señal clara sobre el canal vacío aprendido lo sostiene, 240 ms de cola y cierre inmediato cuando se va una portadora fuerte. Lectura cada 20 ms. La traza añade el suelo aprendido. `radio/test/test_silen.c` en la CI.

- Silenciador: tablas de los niveles 1 a 9 ajustadas con la traza del LBE-1420 (señal fija y débil, 433,4375 MHz).
- Medidor de SINAD: `rt880_diag.py sinad` (12 dB, y 20 dB psofométrico de la UIT-T O.41 con `--psof`) y el procedimiento en `docs/MEDIDA-SINAD.md`, para cuando haya generador calibrado.

- S-meter: con el silenciador cerrado marca S0 (con el canal vacío el RSSI del BK4819 da −84 dBm, S7 en la escala IARU).

- Radio FM comercial: GPO1 del SI4732 en alto tras encenderlo, como la 1.16 (sin ello no se oía).

- Emisora en la RT-880G: la radio FM comercial suena, con el SI4732 (encendido con cristal, deénfasis de 50 µs, sintonía y búsqueda de emisoras, nivel en la traza). El audio pasa al SI4732 con el conmutador U501 (PC4).
- La lateral inferior abre y cierra la radio FM comercial (el cambio no había entrado en el PR 79).
- SCAN: ▲ / ▼ mantenida en Operación (o F > SCAN), en VFO por la banda y en MR por las memorias; para con señal y sigue 2 s después.
- ARS: desplazamiento automático de repetidores según la región IARU (Ajustes > FM > ARS, encendido de fábrica).
- *Backlight* (la pantalla se apaga sola; la primera tecla solo la enciende) y *Key light* (luz del teclado), en DISPLAY.

- Emisora en la RT-880G: en CW las laterales seguían siendo el manipulador, que en solo recepción no existe, y no se podía salir del modo con la lateral 2. Ahora conservan sus funciones.
- Lateral inferior (lateral 2): de fábrica abre y cierra la radio FM comercial (antes MODE, que ya está en `*`).
- Emisora en la RT-880G: el altavoz no sonaba nunca, porque PF8 (el amplificador) no estaba como salida. La emulación ya lo comprueba.
- Emisora en la RT-880G: el ajuste Squelch (0 a 9) no se usaba; el silenciador era fijo. Ahora cada nivel pide menos ruido y glitch y más RSSI, con margen para cerrar. Una línea por segundo por el cable con dBm, ruido, glitch y nivel para ajustar las tablas.

Probado en la radio de Manuel el 2026-12-29 ([COMPROBACIONES](docs/COMPROBACIONES.md)).

- **La emisora en la radio** ([`radio/`](radio/README.md)): `emisora/` sobre los drivers del diagnóstico. Solo recepción en FM, la flash solo de lectura, la emisión cerrada. Reloj de **120 MHz** con el PLL (antes 8 MHz: la pantalla tardaba 0,6 s en pintarse y las teclas se perdían). Teclado, PTT y GPS atendidos también entre franjas de la pantalla.
- **Cabecera**: hora local HH:MM, fijo del GPS (3D, 2D, FIX o --) y la pila con el relleno del color de la carga, sin número.
- **Arranque**: la pila inicial va a `0x2000BFF8`. Con `0x2000C000`, el final justo de la RAM, el cargador de Radtel no arranca la aplicación; `verify_release` y `rt880_carga` la rechazan.
- **Pantalla**: `0x36` = `0x00` (vertical, 240 × 320, RGB), confirmado en la radio.
- **Carga y copia**: `tools/rt880_carga.py` sigue la captura USB del actualizador de Radtel; `rt880_copia.py` reconecta y sigue por tramos (`--sigue`); `faro/` y `faro_fabrica.py` para aislar fallos de arranque.
- **Documentación**: flash Winbond W25Q32JV-IQ (tiempos, registros, protección), PA5 medido, teclado y laterales de la 880G.

## 0.0.1 (preliminar)

Primera versión que se carga en la radio: el **diagnóstico solo de recepción** (`diag/`). Notas: [`docs/releases/v0.0.1.md`](docs/releases/v0.0.1.md).

- Informe del hardware por el cable, barras de colores, recepción en FM con altavoz y captura de audio para la prueba de PA5. No puede transmitir ni escribir la flash.
- `tools/verify_release.py`: comprueba la imagen (tamaño, vectores), el SHA-256 y la firma Ed25519 antes de cargar; `tools/firmar_release.sh` firma una release; `.github/workflows/release.yml` adjunta la imagen, el ELF y las sumas al publicarla.
- `VERSION` (0.0.1); fuera de una release, la imagen lleva el commit detrás (`0.0.1-dev+abc1234`).
- Compilación reproducible.
- Sin probar en una radio. La emisora (núcleo de señal, pantallas, APRS, CW…) sigue probada solo en el PC y sin unir a la placa.
