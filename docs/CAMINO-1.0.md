# Camino a la 1.0.0

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later

La **1.0.0** será la primera versión pública (Manuel, 2026-12-30). Hasta entonces, `VERSION` va por la 0.0.6 y no se
publica ninguna release. Esta lista dice qué tiene que cumplir. Las medidas se hacen como dice [CALIDAD](CALIDAD.md) y
se apuntan en [COMPROBACIONES](COMPROBACIONES.md).

**Dónde estamos (2027-01-02).** Con la 0.0.6, lo que se podía probar en casa está probado
([notas](releases/v0.0.6.md)). Quedan tres bloques, por este orden:

1. **Exterior:** *Auto* frente a *Factory* en AM, un canal de 8,33 kHz activo, la identificación de un VOR, los avisos
   APRS y la cuenta de estaciones.
2. **Laboratorio** (atenuadores el 3 de enero, tinySA Ultra+ y LiteVNA desde el 5, BECEN el 8): sensibilidad, SINAD,
   RSSI calibrado, cristal, tabla de ganancia y cuánto entra por cada toma de antena. De aquí sale la 0.0.7.
3. **Lo que falta por programar** para la 1.0: el SI4732 por debajo de 28 MHz, el módem CMX868, el perro guardián y,
   al final, la emisión (apartado 3), que no se abre sin carga artificial, vatímetro y analizador.

Leyenda: ✅ hecho y probado en la radio · 🟡 hecho, falta probarlo en la radio · ⬜ por hacer · ❓ por decidir.

## 1. Recepción (puerta P2)

| | Criterio | Estado y cómo se comprueba |
|---|---|---|
| ✅ | FM en VHF y UHF con altavoz, silenciador por niveles y S-meter | Con el DM-32 y el LBE-1420 (2026-12-29 y 30) |
| 🟡 | Silenciador con la lógica de WAVE-X+ | Repetir la prueba del LBE-1420 con la traza (`suelo`) |
| ✅ | Radio FM comercial (SI4732) | Suena bien y busca emisoras; **RDS probado** (Manuel, 2027-01-01). EON, sin confirmar aparte |
| 🟡 | APRS 1200 por PA5 | ~~Una baliza real en la lista de estaciones~~ (hecho, 2026-12-30); **AX.25, FX.25 e IL2P** desde un DM-32 con WAVE-X+ 2.1.52, en la radio (2027-01-02); falta el [TNC Test CD](pruebas/APRS-TNC-CD.md) por audio: ≥ fábrica |
| 🟡 | Error del cristal corregido (*Freq trim*) | Portadora sin PA + RSPdx-R2 con el LBE-1420; < 0,5 ppm tras el ajuste ([CALIBRACION-CRISTAL](CALIBRACION-CRISTAL.md)) |
| ⬜ | Sensibilidad ≥ fábrica | 12 dB SINAD, y 20 dB psofométrico a −107 dBm o menos (el límite de la EN 300 086), con generador calibrado ([MEDIDA-SINAD](MEDIDA-SINAD.md)). El medidor del PC ya cumple el ETR 027 |
| ⬜ | Ruido propio | RSSI sin antena con la pantalla quieta y pintando: ≤ 1 dB de diferencia |
| 🟡 | AM de banda aérea | **Se oye bien desde la 0.0.6** (Manuel, 2027-01-01: estaciones aeronáuticas, con el audio 8 dB más alto): el programa apagaba el receptor. Los canales de 8,33 kHz, probados en pantalla (2027-01-02). Falta: oír uno activo, decidir entre *Auto* y *Factory* y la identificación de un VOR ([PLAN-RF](pruebas/PLAN-RF.md)). 10 dB (S+N)/N ≥ fábrica |
| 🟡 | **SSB y CW en recepción** (Manuel, 2026-12-30: entran en la 1.0) | BK4819 de 28 MHz arriba con la receta de WAVE-X+: hecho en la 0.0.5; CW y USB probados en 2 m, bien centrados (2026-12-31). Falta el SI4732 por debajo, con su parche ([ficha 02](drivers/02-bk4819.md), [ficha 10](drivers/10-audio-dsp.md)). Ruido y selectividad frente a fábrica |
| ⬜ | **Módem CMX868** (Manuel, 2026-12-30: se aprovecha) | En recepción, a la vez que el decodificador de PA5: la trama que saquen los dos entra una vez (como en el simulador). En emisión, AFSK 1200 limpio para el APRS. Hoy `modem=sin_probar`: primero que conteste por C-BUS |
| ✅ | La hora por RDS, sin GPS | En la radio (2027-01-02): en ámbar, y `clock: RDS` en la traza |
| ✅ | **MDC-1200** en FM de voz | En la radio (2027-01-02), con un DM-32: sale la identificación. Solo se muestra |
| ✅ | Pantalla **ALLSTAR** | En la radio (2027-01-02): orden, nodo, BACK y `TX LOCKED`. Emitir, después de la 1.0 |
| ✅ | Memoria compartida entre decodificadores | En la radio (2027-01-02): APRS, VOR, DIAG y vuelta; pila máxima 1772 de 10 560 |
| ✅ | Tono de socorro de 121,5 MHz sin falsas alarmas | En la radio (2027-01-02), con ruido. En el PC, 21 grabaciones reales |
| ✅ | USB y CW en 2 m, y MDC, APRS y DIAG con el DM-32 al lado | En la radio (2026-12-31 y 2027-01-02) |
| 🟡 | **TNC KISS** en recepción | La radio saca las tramas por el cable (2027-01-02, leídas con Python); falta verlas en PinPoint APRS ([KISS](KISS.md)) |
| 🟡 | Pantalla **DIAG** y la traza | Los mismos números en FM de voz y en la radio comercial (2027-01-02). Falta con generador: SINAD con tono de 1 kHz |
| ⬜ | Las dos tomas de antena | Primer intento sin conclusión (2027-01-02): se mide en el laboratorio cuánto entra por cada una |

## 2. Lo que se guarda y la robustez

| | Criterio | Estado y cómo se comprueba |
|---|---|---|
| ✅ | **Ajustes y memorias guardados en la flash** | Hecho (2026-12-30): la emisora protege la calibración con el propio chip (`50` + `01` = `0x68`, volátil, 8 KB) tras comprobar que bloquea, y solo entonces escribe. Probado en la radio el 2026-12-30; falta la copia final comparada ([COMPROBACIONES](COMPROBACIONES.md)) |
| ⬜ | Corte de batería en cualquier instante sin perder ajustes | Quitando la batería durante una escritura, varias veces |
| ⬜ | Corrección de frecuencia de fábrica por banda, o confirmar que basta el *Freq trim* | Comparar con la portadora |
| ⬜ | Perro guardián y registro del último fallo, legible por el cable | — |
| ✅ | El bootloader y la calibración nunca se escriben | `policy.c`, la emulación y las mutaciones de la CI |

## 3. Emisión (puertas P3 y P4)

| | Criterio | Estado y cómo se comprueba |
|---|---|---|
| ⬜ | **La 1.0 emite** (Manuel, 2026-12-30): FM, **CW** y **SSB**, y APRS | Todo lo de abajo antes de la primera emisión con antena |
| ⬜ | **17, 15 y 12 m**: CW en los tramos de la IARU | Dentro de los 18–32 MHz de fábrica. El apéndice 3 de la UIT pide 43 + 10·log P o 50 dB y fábrica dio −20 a −26 dBc: **hace falta un filtro paso bajo externo por banda** (23 a 29 dB más; [ESPURIAS](normas/ESPURIAS.md)), y medir con él |
| ⬜ | **10 m** (28,000–29,700 MHz): CW, SSB y FM (y AM) | Dentro del rango de TX de fábrica (18–32 MHz). Mismas medidas que en 2 m y 70 cm; segmentos del plan de la región |
| ⬜ | **CB-27** (26,960–27,410 MHz): preparada para EN 300 433 y **cerrada** (`CB: RX ONLY`) | Canales, modulaciones y límites en el firmware ([CB27](CB27.md)). Contrastada con el texto completo de la norma (2026-12-30): **los armónicos 2.º y 4.º piden −54 dBm (−90 dBc con 4 W) y la radio da −32 dBc en 27 MHz: hace falta un filtro paso bajo externo**. Para abrirla: el filtro, las pruebas de la norma, la declaración de conformidad del equipo modificado y `CB27_CONFORME` = 1 (Manuel, 2026-12-30: tras las pruebas, solicita la aceptación) |
| ⬜ | FM y APRS | El camino de fábrica: BK4819 con su modulador; APRS por el CMX868 o por los tonos del BK4819 |
| ⬜ | CW | Portadora manipulada con flancos suaves (sin clics: subida y bajada de 5 ms), con el manipulador de WAVE-X+; espectro de los flancos medido |
| ⬜ | Llave externa por el conector lateral (opcional, **aplazada**: Manuel, 2026-12-30; no bloquea la 1.0) | Ajuste `External key`, antirrebote y corte de llave atascada; primero en *Practice* ([LLAVE-TELEGRAFICA](LLAVE-TELEGRAFICA.md)) |
| ⬜ | **SSB: hay que demostrar que se puede** | El BK4819 no tiene modulador de banda lateral (ningún firmware conocido emite SSB con él). La vía posible es la del uSDX: la fase de la voz moviendo el PLL y la envolvente con la polarización del amplificador (`0x36`). Antes de emitir con antena: ancho de banda, supresión de la banda opuesta y de la portadora, e intermodulación con dos tonos, medidas en carga con analizador. Si no cumple, la 1.0 sale sin SSB en emisión |
| ⬜ | Carga artificial de 10 W o más, vatímetro y analizador | Hoy: carga de 2 W, sin vatímetro ([CALIDAD](CALIDAD.md#transmisión)) |
| ⬜ | Potencia, desviación (±3 kHz), fin de TX al soltar la PTT | En carga |
| ⬜ | Armónicos y espurias ≤ norma y nunca peor que fábrica (en 70 cm fábrica da −28,9 dBc) | Analizador con atenuador |
| ⬜ | Desviación de APRS uniforme con 1200 y 2200 Hz | — |
| ⬜ | En CW y SSB: potencia, espurias y armónicos por banda (HF desde 18 MHz, 6 m, 2 m, 70 cm) | El transmisor de HF no sale limpio por debajo de 18 MHz: ahí no se emite |
| ⬜ | Ante cualquier fallo, primero se apaga el PA | Pruebas en la emulación |
| ⬜ | Solo en segmentos autorizados, por región IARU | Pruebas en el PC |

## 4. Para publicar

| | Criterio | Estado |
|---|---|---|
| ✅ | Clave pública en `keys/allowed_signers` | 2027-01-01 ([huella](../keys/README.md)). Firma de prueba correcta en el Windows de Manuel, con contraseña |
| ⬜ | La release firmada | `tools/firmar_release.py`, con la clave de Manuel, cuando exista la release |
| 🟡 | Carga desde el instalador web y vuelta a fábrica | Probado contra un cargador simulado |
| ✅ | Carga con `rt880_carga.py` y vuelta a fábrica | 2026-12-29 |
| ❓ | RT-880 sin GPS | Probada en una RT-880, o la release la marca como sin probar |
| 🟡 | Manuales al día con lo que hace la 1.0: el [manual de usuario](manual/MANUAL-ES.md) en español e inglés, MANEJO, README, notas [`v1.0.0.md`](releases/v1.0.0.md) (borrador) | Con cada cambio |
| ✅ | El repositorio público | Lo es (visto el 2027-01-01). Historial revisado: sin firmware de Radtel, copias de flash, claves ni correos |
| ✅ | Avisos de terceros con cada release | [AVISOS](../AVISOS.md); la release los adjunta con la licencia |
| ✅ | Datos del AIP de ENAIRE en la lista de VOR | Información pública: se cita la fuente y su fecha ([AVISOS](../AVISOS.md)). Decisión de Manuel, 2027-01-01 |
| ✅ | Aviso de equipo no homologado | Manual y notas ([CONFORMIDAD](normas/CONFORMIDAD.md)) |
| ⬜ | `VERSION` a 1.0.0 y la entrada del CHANGELOG | Lo prepara Claude; la etiqueta la crea Manuel |

## 5. Después de la 1.0

Ideas apuntadas, sin fecha y sin compromiso. Ninguna retrasa la 1.0.

| Qué | Para qué | De qué depende |
|---|---|---|
| **DTMF en emisión** | órdenes a repetidores, EchoLink y nodos de AllStarLink. La pantalla de AllStarLink ya está (0.0.6): falta solo que emita, y guardar los últimos nodos | la emisión abierta; el generador del CMX868 o del BK4819 ([ficha 05](drivers/05-cmx868.md#tonos-dtmf-y-llamada-selectiva)) |
| **DTMF y llamada selectiva de 5 tonos, en recepción** | ver quién llama; solo se muestra | los detectores propios del BK4819, con sus registros por leer |
| **Modo «radio de nodo»** (AllStarLink, EchoLink, Dire Wolf, VARA FM desde el PC) | la RT-880G como radio de un nodo: silenciador fijo, sin ahorro que corte el audio, pantalla apagada y tiempo máximo de emisión | la emisión abierta y un cable de audio externo (AIOC o adaptador CM108): la radio no tiene audio por USB. La señal de portadora la saca el programa del PC por software. El programa del nodo corre en el PC o la Raspberry; en el firmware no hay nada suyo que portar |
| **KISS en las dos direcciones** | emitir lo que manda el programa del PC ([KISS](KISS.md)) | la emisión abierta; es el último paso |
| **MDC-1200 por el módem del BK4819** | ahorrar procesador, y emitir la identificación ([MDC1200](MDC1200.md)) | los registros `0x58`–`0x5F`, por leer |
| **Reposo del CMX868** fuera de APRS | batería | medir cuánto ahorra |
| **Manipulador externo** | CW con pala | anotado en [LLAVE-TELEGRAFICA](LLAVE-TELEGRAFICA.md) y [CONECTOR-LATERAL](CONECTOR-LATERAL.md) |
| **Radiosondas RS41 y globos de aficionado** (pendiente de validar, Manuel 2027-01-02) | verlas y salir a recogerlas: modelo o indicativo, posición, altitud, subida o caída, rumbo y distancia. Vista previa hecha. La RS41 (FM, 400–406 MHz, 4800 Bd) se decodificó en el PC con una grabación real, también a 12 kHz. Los globos de aficionado (Horus 4FSK de 100 Bd en 70 cm, por USB; APRS ya se recibe) emiten a menudo con sondas RS41 recicladas con el firmware RS41ng | que el audio de la radio deje pasar 2,4 kHz (RS41) y que la USB en UHF funcione (Horus); una grabación de Horus para probar; unos 2–3 KB de flash |

