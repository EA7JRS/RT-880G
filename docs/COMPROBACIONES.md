# Comprobaciones en la radio

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

Lo que se ha comprobado en una RT-880G real y lo que falta. Cada prueba se hace con la herramienta indicada, y al
terminar se vuelve a la 1.16 de fábrica (`py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin`).

Leyenda: ✅ comprobado · ❌ falló (y se arregló) · ⬜ pendiente. Radio de Manuel (EA7JRS), firmware de fábrica 1.16.
Última revisión: 2027-01-01 (pruebas de la 0.0.6, en curso; [qué probar](releases/v0.0.6.md)).

## 1. Copia de seguridad y vuelta a fábrica

| | Comprobación | Cómo | Resultado |
|---|---|---|---|
| ✅ | Copia completa de la flash externa, dos veces, idénticas | `tools/rt880_copia.py` ([COPIA](COPIA.md)) | 2026-12-28. Tras cortes del cable, con `--sigue` |
| ✅ | La imagen 1.16 del `.zip` de Radtel es la conocida | `rt880_copia.py radtel` | `eaef215c…` |
| ✅ | Cargar con nuestra herramienta y volver a fábrica | `tools/rt880_carga.py` | 246 de 246 bloques en 81 s; la radio rearranca sola |
| ✅ | La 1.16 rellena con FF arranca | `v116-ff.bin` | El relleno no importa |
| ✅ | Recuperar la radio sin aplicación (tras cargas cortadas) | actualizador de Radtel | Varias veces; el cargador de arranque espera sin límite |

## 2. Arranque de nuestro código

| | Comprobación | Cómo | Resultado |
|---|---|---|---|
| ❌→✅ | El cargador de Radtel salta a nuestra aplicación | `diag/faro` | **No salta con la pila en `0x2000C000`**; sí con `0x200099C8` y con `0x2000BFF8`. Ahora la pila va a `0x2000BFF8` y `verify_release` rechaza el final justo |
| ✅ | PA9 es la luz del teclado y PA4 la de la pantalla | `faro_fabrica.py` | Parpadean alternadas |
| ✅ | El diagnóstico arranca y responde por el cable | `rt880_diag.py informe COM3` | Informe completo, `bloqueos=0` |
| ✅ | La emisora arranca | `radio/` | Con la pantalla de Operación |
| ❌→✅ | La emisora no se queda en negro | `radio/` | A 8 MHz, leer la flash costaba ~15 s y el perro guardián la reiniciaba; ahora ~2,5 s a 8 MHz y menos con el PLL |
| ✅ | La emisora a **120 MHz** con el PLL | `rt880_diag.py escucha` | 2026-12-29: el cable dice `reloj 120 MHz (PLL)` |
| ❌→✅ | Carga tras errores `87` y «no contesta» | `rt880_carga.py` | 2026-12-29: batería cargada, batería fuera 10 s, cable y PC reiniciados; luego carga bien |

## 3. Microcontrolador y memorias

| | Comprobación | Resultado |
|---|---|---|
| ✅ | Identificador y tamaño | `700A3246`, 256 KB: AT32F423RCT7 |
| ✅ | Reloj heredado del cargador | PLL en marcha desde el HICK, sin cristal externo |
| ✅ | Flash externa | **Winbond W25Q32JV-IQ** (`EF4016`), registros `00 02 60`: sin protección, `QE` = 1 fijo |
| ✅ | Zona de datos `0x0E0000`–`0x0FFFFF` | Vacía en fábrica |
| ✅ | Calibración | Marca `9A` y CRC leídos; nunca se escribe |
| ✅ | Zonas de seguridad de la flash | Vacías |
| ✅ | Protección volátil de la calibración (`50` + `01` = `0x68`) | 2026-12-30: la emisora la comprueba y la pone antes de escribir; el cable dijo `flash: se guarda; calibracion protegida por el chip`. Falta la copia final para ver que solo cambió nuestra zona |

## 4. Pantalla y teclado

| | Comprobación | Resultado |
|---|---|---|
| ❌→✅ | Orientación y colores | Con `0x36` = `0xA8` salían tumbadas y con rojo y azul cambiados; con **`0x00`**, ocho barras verticales en su orden y el cuadrado rojo arriba a la izquierda |
| ✅ | Las 16 teclas de la matriz | Orden `K`: todas; **MENU = verde (izquierda), EXIT = naranja (derecha)** |
| ✅ | Laterales por el ADC | 1312 la inferior, 2454–2456 la otra, 4092–4095 sin tecla. No hay tercera |
| ✅ | PTT | Se lee; no transmite |
| ❌→✅ | Teclas en la emisora | A 8 MHz se perdían; a 120 MHz y leídas también mientras se pinta, van bien (2026-12-29) |
| ❌→✅ | Selector de modo en CW | Se quedaba en CW: las laterales eran el manipulador, que en solo recepción no existe. Arreglado (PR 79) |
| ✅ | Laterales de la emisora | Central: A/B y, mantenida, BAND; inferior: radio FM comercial y, mantenida, THEME (2026-12-29) |
| ✅ | `*` mantenida bloquea el teclado; `#` VFO/MR | Manuel, 2026-12-30 |
| ✅ | **Guardar los ajustes y el VFO** | 2026-12-30: *Backlight* a 5 s sigue tras apagar y encender, y la radio arranca en 144,800 MHz, donde se dejó (de fábrica, 145,500) |
| ❌→✅ | La versión, en la pantalla About | Decía siempre `0.1.0-dev`. Arreglado (PR 118) y visto en la radio el 2026-12-30 |
| ⬜ | Copia final de la flash, con la 1.16, comparada con la de antes | `rt880_copia.py leer`: la calibración y todo lo de fábrica, idénticos; solo puede cambiar `0x3E0000`–`0x3FFFFF` |
| ✅ | Pantalla por el SPI3 y el DMA a 30 MHz | 2026-12-30, emisora `07d50ab`: al encender, imagen con sus colores. (Se dio por negra por error: era el apagado a los 30 s y, en la segunda prueba, el modo de carga) |
| ✅ | Aspecto del modo de carga de Radtel | Pantalla y teclado apagados y LED verde **fijo**. Con nuestra emisora en espera, el verde da un destello cada 2 s |
| ✅ | Pantalla en reposo con la luz apagada | 2026-12-30, emisora `07d50ab`: al pulsar una tecla vuelven la imagen y las luces. Falta comparar el ruido en el receptor |
| ✅ | Reloj del procesador afinado con el GPS | Manuel, 2026-12-30, con la 0.0.4. No necesita posición, solo que el GPS conteste. Falta la cifra: desde la 0.0.5 el cable dice siempre la primera medida, `HICK con el GPS: error ppm …` |
| ✅ | Pantalla con `0x3A` = `0x55` (la hoja del ST7789VW; antes `0x05`) | 2026-12-30, emisora `07d50ab`: colores normales |
| ✅ | *Backlight* y *Key light* | La pantalla se apaga sola y la primera tecla solo la enciende (2026-12-29) |
| ✅ | Cabecera nueva (HH:MM, 3D / 2D / FIX / --, la pila de colores) | Manuel, 2026-12-30 |

## 5. Receptor y audio

| | Comprobación | Resultado |
|---|---|---|
| ✅ | Los dos BK4819 contestan y quedan dormidos | `bk_a_presente`, `bk_b_presente`, `apagado` |
| ✅ | SI4732 | Contesta: PN 32, firmware 1.0 |
| ❌→✅ | Altavoz de la emisora | No sonaba: PF8 (amplificador) sin configurar como salida. Arreglado y comprobado en la emulación (PR 79) |
| ❌→✅ | Recepción solo en el VFO B | Era el modo del VFO A, no el receptor (2026-12-29) |
| ✅ | Recepción FM en 145,500 MHz | Canal vacío: RSSI −83 dBm (sin calibrar), ruido 75, glitch ~110. Con el DM-32 a pocos metros: RSSI +4 a +16, ruido 7–11, glitch 0 |
| ✅ | **PA5 recibe el audio** ([ficha 10](drivers/10-audio-dsp.md)) | `Z0` 8–12 rms, soplido 214–236, portadora 17,7, silbido 64,2; sin recortar |
| ✅ | CTCSS de 100 Hz en PA5 | No llega: el filtro de graves del chip lo corta |
| ⬜ | Respuesta en frecuencia de PA5 (300–3000 Hz) | Con tonos conocidos |
| ⬜ | Nivel en PA5 según el mando de volumen | El esquema dice que baja unos 8 dB del mínimo al máximo |
| ⬜ | Conector lateral: audio por el contacto 1, el 2 es masa o nada, y 6 a masa calla el altavoz | Polímetro, antes de montar un cable ([CONECTOR-LATERAL](CONECTOR-LATERAL.md)) |
| ✅ | Batería RB-6D880: 7,4 V, 2400 mAh | Dato de Manuel, 2026-12-30 |
| ⬜ | Batería: resistencia entre T y −, suelta de la radio | Con polímetro. Unos 10 kΩ a 25 °C que bajan al calentarla en la mano: es un NTC ([ficha 12](drivers/12-alimentacion-carga.md)) |
| ✅ | La base pasa a luz verde con la carga completa | Dato de Manuel, 2026-12-30. No dice a qué tensión corta |
| ✅ | Tensión de la batería recién sacada de la base, con luz verde | **Manuel, 2027-01-01: 8,40 V** recién cargada (la base en vacío, 8,65 V): dentro de lo esperado. Polímetro entre − y +. Esperado, 8,3 a 8,45 V. **Más de 8,5 V: no seguir usando esa base** ([ficha 12](drivers/12-alimentacion-carga.md#la-base-de-carga)) |
| ⬜ | Contacto 5 a masa = PTT | Diagnóstico, orden `K`: `ptt=pulsada (no transmite)`. Es la entrada de la [llave externa](LLAVE-TELEGRAFICA.md) |
| ✅ | PA5 con `0x2B` = `0xC700` (sin filtros ni desénfasis del chip) | 2026-12-30, diagnóstico `07d50ab`: 2200 Hz sube **5,7 dB** respecto a 1200 (el modelo daba 5,5 a 6). Soplido 222 y 174 rms ([cómo](DIAGNOSTICO.md#el-audio-plano-del-chip-aprs)) |
| ⬜ | Audio plano (sin filtro de graves ni desénfasis) | Para DSC, POCSAG, 9600 bd y VARA FM desde el PC |
| ⬜ | Audio del SI4732 en PA5 | Para RTTY, NAVTEX y PSK31 |
| ✅ | **APRS 1200 por PA5** (DMA a 12 kHz), con el audio plano del chip | 2026-12-30, emisora `07d50ab`: **la baliza se decodifica y sale en la lista de estaciones**. Falta medir con señal débil |
| ✅ | La emisora recibe el DM-32 por el altavoz, en VHF y UHF | Traza: vacío dBm −81 a −87, ruido 73–78, glitch 92–133; con el DM-32 al lado, dBm +10 a +15, ruido 7–9, glitch 0 |
| ✅ | Silenciador por niveles (Squelch 4) | Cierra con el canal vacío y abre con el DM-32 |
| ❌→✅ | S-meter con el canal vacío | Marcaba S7 con solo ruido (−84 dBm); ahora S0 con el silenciador cerrado (PR 83) |
| ⬜ | Silenciador con la lógica de WAVE-X+ (`silen.c`, PR 86) | Umbrales 52 a 22, suelo aprendido por tramos de 10 MHz: repetir la prueba del LBE-1420 con la traza (`suelo`) |
| ❌→✅ | Radio FM comercial (SI4732) | Sintonizaba pero no sonaba: faltaba poner en alto GPO1 del SI4732, como la 1.16 (PR 82). Ahora busca, sintoniza y suena: 99,9 MHz −70 dBm SNR 26; 97,8 MHz −66 dBm SNR 29; 89,4 MHz −75 dBm SNR 13; 101,1 MHz −80 dBm SNR 5 |
| ❌→✅ | Radio FM comercial, otra vez | 2026-12-31, 0.0.5: **muda, solo picotazos**. El altavoz se callaba en cada vuelta del programa; el fallo venía de antes; es probable, sin medir, que lo tapara la pantalla lenta. Arreglado y vigilado en la emulación; **probado en la radio** el mismo día, PR 123: se recibe |
| ✅ | FM y APRS, con la 0.0.5 | Manuel, 2026-12-31: igual que antes |
| ✅ | SCAN (▲ ▼ mantenidas) y ARS | Probados por Manuel el 2026-12-29 |
| ✅ | Señal débil con el LBE-1420 en una carga (433,4375 MHz, sin antena, 2026-12-30) | Vacío sin antena: dBm −115 a −119, ruido 55–66, glitch 27–55. Con señal: −112 a −89 dBm, ruido 43 a 14, glitch 5 a 0 |
| ✅ | Tablas del silenciador | Con esa traza: el vacío no abre en ningún nivel; el nivel 1 abre hacia −114 dBm, el 4 hacia −109 y el 9 solo con más de −90 |
| ⬜ | Suelo de ruido con antena (−84 dBm, 30 dB por encima del de sin antena) | Ruido local: PC, cable USB, cargadores; probar lejos del PC |
| ⬜ | RSSI calibrado (dBm reales) | Con generador |
| ⬜ | Portadora de calibración (`rt880g-portadora.bin`) | Que salga sin PA (`pa=apagado`), solo en 144–146 / 430–440 MHz, que se pare a los 30 s y con cualquier tecla. Pasa en la emulación |
| ⬜ | Error del cristal en 145,5 y 433,5 MHz y *Freq trim* | Portadora sin PA + RSPdx-R2 con el LBE-1420: [CALIBRACION-CRISTAL](CALIBRACION-CRISTAL.md). |
| ⬜ | Sensibilidad a 12 dB SINAD (fábrica: 0,22 µV en ancha) y a 20 dB psofométrico (ETSI: −107 dBm o menos) | Con generador calibrado: [MEDIDA-SINAD](MEDIDA-SINAD.md) |
| ✅ | El medidor de SINAD del PC cumple el ETR 027 (§2.2.3) | En el PC, 2027-01-01: quita el tono 59 dB o más (piden 40) y 0,01 dB del ruido (dejan 1). Es la prueba propia de `tools/rt880_diag.py` |
| ⬜ | El medidor de SINAD de la pantalla DIAG, con tono limpio | Generador a −60 dBm con 1 kHz: ha de dar 40 dB o más. Si da menos, el tono del generador no es de 1000 Hz justos |
| ⬜ | Suelo de ruido a 8, 120 y 150 MHz de reloj | Armónicos del reloj en 2 m y 70 cm |

## 6. GPS y batería

| | Comprobación | Resultado |
|---|---|---|
| ✅ | El GPS recibe dentro de casa | Manuel, 2026-12-30 |
| ✅ | El reloj se pone en hora con el GPS, dentro de casa | Manuel, 2027-01-01. Hasta ese día la hora salía solo del GPS |
| ✅ | **La hora del RDS** (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** correcto en la radio. Sin GPS (dentro, recién encendida, o en una RT-880): escuchar una emisora de FM con RDS dos o tres minutos. La hora de la barra aparece en **ámbar**, DISP > reloj dice `TIME SOURCE  RDS`, y la traza, `clock: RDS`. Al coger el GPS pasa a verde, `GPS` y `clock: GPS` |
| ✅ | El GPS, en el exterior | Manuel, 2027-01-01: coge posición rápido y recibe los satélites con muy buena señal, también junto a una línea de alta tensión y antenas de radio. En la traza de esa tarde, `GPS: contesta` cada minuto y el reloj afinado con él (`HICK con el GPS … bien`). Sin cifras: falta apuntar los segundos hasta la primera posición en frío y el número de satélites |
| ✅ | GPS | 9600 bd, 26 sentencias sin errores, GPS + BeiDou |
| ⬜ | Fijo al aire libre | Satélites usados y calidad |
| ✅ | Batería | ADC 1358 ≈ 8,1 V con la fórmula de fábrica |
| ⬜ | Curva real de la batería | Hoy es lineal de 6,8 a 8,4 V. El tope está confirmado: recién cargada en la base mide 8,40 V (Manuel, 2027-01-01; la base, 8,65 V). Con ella, **DIAG dice 8,4 V y 100 %** (Manuel, 2027-01-01): la lectura de la radio coincide con el medidor. Falta la curva al descargar: tabla para rellenar en [BATERIA](pruebas/BATERIA.md) |

## 7. Lo que aún no se hace

| | Comprobación | Requisito previo |
|---|---|---|
| ❌→🟡 | **AM** de banda aérea (0.0.5) | Manuel, 2026-12-31: el receptor de AM responde. LBE-1420 en 125,000 MHz, cerca: con portadora el ruido baja a 15–20; sin ella, 60–75 y −100 dBm. Con esos números, el silenciador al 4 abriría en 133 de 149 medidas con portadora y en ninguna de las 26 del canal vacío. Al analizarlo salió que la tabla de ganancia (de WAVE-X+) no era la de este chip: corregida. **Falta** oír una estación real: ATIS por encima de 120 MHz y un VOR, sin y con filtro de FM comercial. Para esa prueba la traza dice ya el audio que sale del receptor (`af`), y *AM filter* > *Factory* pone la receta de la 1.16 para comparar. **2027-01-01** (Manuel, compilación #522): con *Squelch* a 0, en FM y APRS se oye el ruido y en AM, nada. *AM filter* > *Test* prueba siete recetas seguidas **2027-01-01: la AM suena** (113,000 y 125,7 MHz, con antena). No sonaba porque el programa apagaba el receptor: `0x7E` devuelve `0xB7EE` al escribir `0xB02E` y la comprobación fallaba ([ficha 02](drivers/02-bk4819.md)); el 31 de diciembre sí había traza en AM, así que esos bits no son fijos. Audio subido 8 dB (por probar: `af` debe andar por 100–150 con señal). *AM filter* > *Test* se quitó: dejaba el chip sin sintonizar. Falta: comparar *Wide* con *Factory*, la identificación del VOR (`ident -`) y el ATIS |
| ❌→✅ | RDS de la radio comercial, y su audio | Manuel, 2026-12-31: se recibía la emisora, pero sin RDS; el programa no lo pedía al SI4732. **2027-01-01: el RDS funciona y la calidad del audio en FM comercial es buena.** Sin confirmar aparte: las otras redes (EON), que dependen de que la emisora las mande |
| ✅ | **AM de banda aérea: se oye bien** (0.0.6) | Manuel, 2027-01-01, en el exterior: **recibe estaciones aeronáuticas y se escuchan bien**, con *AM filter* en *Wide* y el audio 8 dB más alto. En la traza, sin estación, `af` de 73 a 81 (por la mañana, 35 a 60; la FM da 160). Falta: comparar con *Factory*, la identificación de un VOR y la sensibilidad con generador |
| ✅ | **APRS en el aire: recibe muchas estaciones** (0.0.6) | Manuel, 2027-01-01, en el exterior: en 144,800 MHz se reciben muchas estaciones, **más que con el DM-32** al lado. Es una impresión, con la antena de cada equipo y sin contar: falta contarlas con `py tools\aprs_oidas.py COM3` (dice cuántas llegan limpias, con bits arreglados o por FEC) y comparar con la lista del DM-32 en el mismo rato |
| ✅ | Tramas APRS por el cable, con la 0.0.6 | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2 y el DM-32 con WAVE-X+ 2.1.52: los tres formatos**, y la baliza sale en la pantalla: `ax25` dos veces (`bits` y `clean`), `fx25` cuatro (dos `clean`, dos `fec`) e `il2p` una (`fec`), con +4 a +17 dBm (las radios juntas, el receptor saturado). De seis ráfagas en el segundo tramo, una sin línea `aprs`. Pila, 1772 de 10 560. Manuel, 2027-01-01: `aprs 144.800000 EA7JRS-7 fx25 fec dBm -2 km - via -`, con el DM-32 al lado. Pila, 1480 de 10 560. Las dos veces ha llegado como `fec` (corregida) con la señal a tope, y la de la tarde en un sitio con mucho ruido de radio: falta probar en sitio limpio, con el DM-32 lejos o en baja potencia, y en AX.25 sin FEC |
| ✅ | Ruido en 144,800 MHz, explicado | Manuel, 2027-01-01: el canal vacío daba **−66 a −72 dBm** con `noise` 75 (otros días, −94). Estaba en el exterior, junto a una línea de alta tensión y antenas de radio: es el sitio, no la radio. **Las medidas de sensibilidad y alcance, en un sitio limpio**; antes de medir, mirar que el canal vacío dé unos −94 dBm |
| 🟡 | **TNC KISS** por el cable (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2: la emisora saca las tramas KISS por el cable** (leídas con un programa de Python a 115200: dos balizas del DM-32, 75 bytes cada una, con la posición y el comentario enteros). **Falta PinPoint APRS**, que no las muestra: ajuste del programa por encontrar. *Cable* > *KISS TNC*, modo APRS, PinPoint APRS a 115200: la baliza del DM-32 aparece en el programa (AX.25, FX.25 e IL2P, una vez cada una); lo que manda el programa da `KISS: TX LOCKED` y no emite; al encender no sale texto; con *Trace* vuelve la traza ([KISS](KISS.md)) |
| 🟡 | **Canales de 8,33 kHz** (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** el canal tecleado, la frecuencia debajo y el paso de 8,33, correctos. Falta oír un canal de 8,33 kHz activo. Banda aérea, AM: teclear un canal acabado en .005, .010 o .015 que esté activo. Arriba, el canal; debajo, `ON` y la frecuencia; se oye centrado. Con *Step* en *8.33 kHz*, ▲ pasa por .000, .005, .010, .015, .025. En el PC: la tabla de la CAP 1573 y los registros del chip |
| ✅ | Tono de socorro de 121,5 MHz sin falsas alarmas (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** en la búsqueda de 121,5 no sale `DISTRESS TONE HEARD` con ruido. En el PC: 21 grabaciones reales, solo salta con la radiobaliza |
| ✅ | **MDC-1200** (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** correcto con una DM-32 que lo emite: sale el identificador. En FM de voz, con un equipo que lo emita: `MDC …` en la pantalla y la línea `mdc` en la traza; con voz y ruido, ninguna falsa ([MDC1200](MDC1200.md)) |
| ✅ | Pantalla **ALLSTAR** (0.0.6) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** se maneja: orden, nodo, BACK y `TX LOCKED`. Manuel, 2027-01-01: aparece en la radio. Falta manejarla: Menú F, SYSTEM, `#`: elegir orden, teclear un nodo, BACK borra, OK dice `TX LOCKED` y el nodo queda en LAST NODES; `*` y `#` pasan por ellos. No emite (el LED no se pone rojo) |
| ✅ | Memoria compartida (R1–R3 del [estudio](ESTUDIO-MEMORIA.md)) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** APRS, VOR, DIAG y vuelta a APRS, correcto. Mayor `stack`: 1772 de 10 560. APRS decodifica; pasar a un VOR y a DIAG (SINAD), volver y APRS sigue decodificando. Anotar el mayor `stack … of …` de la traza tras pasar por todas las pantallas. **2027-01-01:** APRS decodifica con la zona compartida; `stack 1448 of 11792` decodificando, 880 en reposo |
| 🟡 | Tramas APRS por el cable (`tools/aprs_oidas.py`) | **2027-01-01, en la radio:** sale la línea de cada trama, con su forma y su nivel (`aprs 144.800000 EA7JRS-7 fx25 fec dBm -3 km - via -`, el DM-32 al lado: satura, y el FEC la arregla). Falta la distancia (¿mismo indicativo y SSID en las dos radios, o sin posición del GPS?) y contar con `aprs_oidas.py` |
| ⬜ | Identificación de VOR (Morse de 1020 Hz) | Hecha el 2026-12-31. En la radio: la pantalla da las letras del VOR; la traza, `ident` |
| ✅ | **CW en 2 m** (0.0.5) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** repetido, correcto. Manuel, 2026-12-31: se oyen los tonos de un DM-32 con WAVE-X+, que emite portadora limpia, y el tono cambia al mover el dial. Centrado: ver la fila de USB |
| ✅ | **USB**: el tono sigue a la frecuencia (0.0.5) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2:** repetido, correcto. Manuel, 2026-12-31: varía al mover el DM-32 o la RT-880G. **Bien centrado:** con el DM-32 en CW en 144,050, el tono desaparece con el dial en 144,0497 (300 Hz, unas 2 ppm entre los cristales de las dos radios). El chip no añade desplazamiento |
| ❌→✅ | Paso fino en USB, LSB y CW | 2026-12-31: el paso era el de FM. Ahora, propio, desde 10 Hz, y sin corte al afinar. **Probado en la radio** (Manuel, 2026-12-31, PR 123): cada modo con su paso |
| ⬜ | Tabla de ganancia de AM, USB, LSB y CW (0.0.5, PR 128) | LBE-1420 en *Low Power* **por cable**, con *DC block* y 42 dB de atenuadores, y de 2 en 2 hasta 20, en 125 MHz y en 1 MHz (armónico 125): `dBm` sube lo mismo que se quita ([material y pasos](pruebas/PLAN-RF.md#lo-que-hay-en-el-taller-manuel-2026-12-31)) |
| 🟡 | Pantalla **DIAG** y `tools/traza.py` (0.0.5) | **Manuel, 2027-01-02, con la 0.0.6-dev+021c3e2: los números de la pantalla coinciden con los de la traza**, en FM de voz (144,800, canal vacío: −83 dBm, ruido 75, SNR 4–5, audio 210, silenciador cerrado) y en la radio comercial (99,9 MHz: −71 dBm, SNR 24–26); `sinad … no 1 kHz tone` sin generador. Pila, 1116 de 10 560. Falta: las dos trazas a la vez con la DM-32 y la parte con generador. Los números de la pantalla, los mismos que la traza; con la DM-32 (*Cable = Debug log*) a la vez, dos trazas y un resumen. Con un generador en FM y tono de 1 kHz, SINAD parecido al de la DM-32 con la misma señal |
| ✅ | Pantalla con letra más grande y más contraste (0.0.5, PR 124) | Manuel, 2026-12-31: **se lee mejor a la vista**. Queda mirarla al sol y de noche |
| ⬜ | Las dos tomas de antena | **Manuel, 2027-01-02, primer intento, sin conclusión:** en la radio comercial, los mismos niveles con la antena en una toma y en la otra (97,8 MHz −66 / −65 dBm; 99,0 MHz −83 / −84), con emisoras fuertes y el cable USB puesto, que hace de antena. **Se deja para el laboratorio**, con generador y atenuadores: cuánto entra por cada toma. RDS, todos los grupos buenos. Radio comercial con la antena en la 1 y en la 2: ha de llegar mucho más fuerte en la 2 (`fm … dBm` en la traza). VHF, al revés |
| ⬜ | **USB, LSB y CW** de 28 MHz arriba (0.0.5) | LBE-1420 en 144,300: en USB, con el dial 1 kHz por debajo, tono de 1000 Hz, y con el dial en la portadora, casi nada; en CW, tono de 700 Hz en el dial ([orden](releases/v0.0.5.md)). Luego, una estación de verdad |
| ⬜ | AM, SSB y CW por debajo de 28 MHz | Falta el SI4732 en onda corta, y su parche para banda lateral |
| ⬜ | Módem CMX868 (`modem=sin_probar`) | — |
| ⬜ | DSC de onda media y corta | Falta el SI4732 en onda corta. En el PC, cuatro grabaciones reales leídas, cinco llamadas ([DECODIFICADORES](DECODIFICADORES.md#dsc-de-onda-media-y-corta)) |
| ❌→✅ | Avisos APRS: *Pop-up card* | Venía en *Off* de fábrica (desde la 0.0.4, 5 s). 2026-12-30: con 5 s sale `NEW STATION` con la baliza, y no se repite con la segunda. Baliza en 144,800 MHz: de −1 a +16 dBm sin calibrar, ruido 11–14 |
| ⬜ | Avisos APRS: Favourite ringer, Range ringer y Voice Alert | Probados solo en el PC |
| ⬜ | Corrección de frecuencia de fábrica por banda | Está en la calibración; aún no se aplica |
| ⬜ | **Emisión** | Carga artificial, medidor de potencia y analizador; armónicos en 70 cm primero ([ficha 03](drivers/03-rf-rutas-calibracion.md)) |
