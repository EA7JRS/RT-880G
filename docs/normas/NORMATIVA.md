<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Normativa a la que se sujeta el firmware

Este documento recoge las normas que afectan a este firmware propio de la Radtel RT-880G y, para cada una, qué hace el firmware para cumplirla. Es documentación técnica del proyecto, **no asesoramiento jurídico**. Las normas de ETSI, IEC y UIT se citan por su número, sin reproducir su texto.

Estado: **nada está probado en una radio**. La transmisión está cerrada en el código hasta que la recepción esté validada y se haya medido con carga artificial ([PLAN-RF](../pruebas/PLAN-RF.md)).

## 1. Quién responde de qué

| Parte | Norma | Responsable |
|---|---|---|
| El equipo en el mercado: marcado CE, declaración UE de conformidad | Directiva 2014/53/UE (RED), en España el [Real Decreto 188/2016](https://www.boe.es/buscar/act.php?id=BOE-A-2016-4444) | Radtel, con su firmware de fábrica |
| El uso de la estación: bandas, potencia, indicativo | [CNAF](https://www.boe.es/buscar/act.php?id=BOE-A-2026-15661) y [Reglamento de radioaficionados](https://www.boe.es/buscar/act.php?id=BOE-A-2013-7624) | El radioaficionado que la usa |
| Lo que el firmware permite y bloquea | Las de este documento, aplicadas en el código | Este proyecto |

- **Qué papeles hacen falta** en cada caso (uso propio, publicarlo, vender radios): [CONFORMIDAD](CONFORMIDAD.md).
- Un firmware propio **no homologa** el equipo y no puede declarar su conformidad.
- El anexo I de la RED deja fuera los equipos que los radioaficionados construyen o modifican para su uso y no ponen en el mercado. Que eso cubra una radio comercial con firmware cambiado por su dueño es una interpretación **sin confirmar**.
- Lo que no es de aficionado (CB, PMR-446, marina, aérea, radiodifusión) solo se **recibe**. La CB se deja preparada para emitir según EN 300 433, cerrada hasta tener la conformidad del equipo modificado ([CB27](../CB27.md)). Tener MMSI o licencia de CB no homologa el equipo para transmitir en esas bandas.

## 2. Leyes y órdenes de España

| Norma | Qué regula | Cómo se aplica | Estado |
|---|---|---|---|
| [Orden TDF/732/2026](https://www.boe.es/buscar/act.php?id=BOE-A-2026-15661), CNAF, en vigor desde el 18-7-2026 (deroga la ETD/1449/2021) | Atribución de frecuencias y notas UN | Transmisión solo en los segmentos de aficionado; detalle en [BANDAS](BANDAS.md) | leído |
| [Orden IET/1311/2013](https://www.boe.es/buscar/act.php?id=BOE-A-2013-7624), Reglamento de radioaficionados | Indicativo, codificación, estaciones automáticas, equipos propios | Véase el apartado 5 | leído el texto de 2013; **falta el consolidado de 10-4-2015** |
| [Real Decreto 188/2016](https://www.boe.es/buscar/act.php?id=BOE-A-2016-4444) (transpone la RED) | Comercialización y uso de equipos radioeléctricos | Responsabilidad de Radtel (apartado 1) | consultado |
| Reglamento de Radiocomunicaciones de la UIT, apéndice 3 (rev. CMR-12) | Espurias del transmisor: aficionados bajo 30 MHz, 43 + 10·log P o 50 dB; desde 30 MHz, o 70 dBc | `emisora/src/espurias.c`; con las medidas de fábrica, HF y 70 cm necesitan **filtro paso bajo externo** ([ESPURIAS](ESPURIAS.md)) | leído (tabla I) |
| Reglamento de CB-27, Orden ITC/4096/2006 | Equipos y uso de la CB | Solo recepción hasta que el equipo con este firmware sea conforme con EN 300 433: el firmware lo deja preparado ([CB27](../CB27.md)) | sin leer |

## 3. Normas armonizadas del equipo (las del fabricante)

Son las que Radtel tendría que cumplir con su firmware. Este proyecto solo las usa como referencia y **no declara cumplirlas**.

| Norma | Qué cubre |
|---|---|
| ETSI EN 301 783 V2.1.1 (2016-01) | Equipos de aficionado comerciales: uso del espectro (RED art. 3.2) |
| ETSI EN 301 489-1 y EN 301 489-15 V2.2.1 (2019-04) | Compatibilidad electromagnética de equipos de aficionado comerciales (RED art. 3.1 b) |
| ETSI EN 303 345-1 y EN 303 345-3 V1.1.1 (2021-06) | Receptores de radiodifusión; la parte 3, FM de 87,5 a 108 MHz: sensibilidad, selectividad y bloqueo |

## 4. Normas técnicas que sigue el firmware

### Transmisión y recepción de aficionado

| Norma | Para qué | Dónde |
|---|---|---|
| Planes de banda de la IARU, regiones 1, 2 y 3 (*VHF Handbook* 10.03, R3-004 rev. 2) | Segmentos por modo y región; la región sale de la posición o se fija a mano | [BANDAS](BANDAS.md), `emisora/src/bandas.c` |
| ETSI EN 301 178 V2.2.2 (§9.3), EN 300 220-2 V3.3.1 (§4.2.1) | El mismo criterio de 20 dB de SINAD en VHF marino portátil y en corto alcance | [MEDIDA-SINAD](../MEDIDA-SINAD.md); solo como referencia |
| ETSI ETR 027 (§2.2.3) y TR 100 027; ETR 028 y TR 100 028 | Filtro del medidor de SINAD; incertidumbre de la medida | `tools/rt880_diag.py` (prueba propia), [PLAN-RF](../pruebas/PLAN-RF.md) |
| ETSI EN 300 086 V2.1.2, §8.1 | Método de medida de sensibilidad (20 dB de SINAD) | [PLAN-RF](../pruebas/PLAN-RF.md); solo como método |
| Reglamento de Radiocomunicaciones de la UIT (2020), artículos 15, 19 y 25 | Lo que toca a una estación de aficionado: identificarse a intervalos cortos (25.9, 19.4), no codificar para ocultar el significado (25.2A), la potencia mínima necesaria (15.2), nada sin identificar (15.1). Sin indicativo no hay baliza |
| Clase de emisión A1A (Reglamento de Radiocomunicaciones de la UIT, apéndice 1) | Telegrafía con manipulador | `emisora/src/cw.c` |

### APRS y paquetes

| Norma | Para qué |
|---|---|
| APRS 1.0.1, con las ampliaciones 1.1 (DAO) y 1.2 | Formatos de posición, Mic-E, mensajes, PHG/DFS, telemetría; los mismos vectores que el resto del ecosistema (`aprs-core`) |
| AX.25 2.2 | Tramas, direcciones y FCS |
| FX.25 e IL2P (con su CRC) | Corrección de errores; se reciben todas y se transmite la elegida |
| Paradigma *New n-N* de la IARU Región 1 | Solo `WIDEn-N` con N pequeño; el firmware avisa de rutas que cargan la red |

### Escucha de seguridad (solo recepción)

| Norma | Servicio |
|---|---|
| UIT-R M.493 (rev. 10 en la VHF; rev. 15 para la onda media y corta) | Llamada selectiva digital (LSD/DSC), canal 70 y bandas de MF/HF |
| ARINC 618 (ACARS, enlace en VHF) | MSK de 2400 baudios, paridad, CRC y forma del bloque. De memoria y de acarsdec: la norma es de pago y no se ha leído. Contrastado con una grabación real |
| ETSI EN 301 025 V2.1.1, cláusula 10 | Método de prueba del receptor de DSC (BER ≤ 10⁻²); solo como referencia de medida |
| Cospas-Sarsat C/S T.001 | Radiobalizas de 406 MHz, primera generación |
| NWSI 10-1712 y 47 CFR parte 11 (EE. UU.) | Avisos meteorológicos SAME de NOAA Weather Radio |
| OACI, Anexo 10, vol. I | VOR, radial e identificación en Morse |
| Canalización de 8,33 kHz de la banda aérea: Reglamento (UE) 2023/1771 (artículo 3 septies) y [AIC 10/23](https://aip.enaire.es/AIP/) de ENAIRE | Número de canal y frecuencia, filtro y paso de la banda aérea (`emisora/src/canal_aire.h`): 118,005 es 118,0000; 118,010, 118,0083; 118,015, 118,0167. Siguen a 25 kHz, entre otras, 121,500, 123,100 y las de ACARS (131,525, 131,725 y 131,825). |
| *Elementos técnicos para la gestión de frecuencias en espacios complejos: entornos aeronáuticos* (2009) | Por qué en España quedan canales de 25 kHz: la portadora desplazada (*offset carrier*) no cabe en 8,33 kHz. Su plan de canales está superado por el AIC 10/23 |
| Reglamento de Radiocomunicaciones de la UIT (2020), nota 5.200 | 121,5 MHz, emergencia aeronáutica; 123,1 MHz, su auxiliar |
| ENAIRE, AIP España, GEN 2.8 (declinación de 2025) | Comprobación del modelo WMM-2025: 12 aeródromos, 0,12° como mucho (`core/test/declinacion.c`) |

### Radiodifusión (solo recepción)

| Norma | Para qué |
|---|---|
| EN 50067 / IEC 62106 | RDS: PI, PS, radiotexto, RadioText+, hora, frecuencias alternativas y EON (grupos 14A y 14B); juego de caracteres del anexo E |
| ETSI EN 303 345-3 | Prestaciones del receptor de FM; son del fabricante (apartado 3) |

Las normas de transmisión de radiodifusión (ETS 300 384, EN 302 018, UECP de IEC 62106-10) y el Plan Técnico Nacional de FM **no aplican**: la radio nunca emite entre 87,5 y 108 MHz.

### GPS

| Norma | Para qué |
|---|---|
| NMEA 0183 | Lectura del receptor GPS; resumen en [NMEA-0183](NMEA-0183.md) |

## 5. Lo que el firmware impone

| Regla | De dónde sale | Cómo lo hace el firmware | Estado |
|---|---|---|---|
| Transmitir solo en bandas de aficionado | CNAF | Transmisión bloqueada fuera de los segmentos de [BANDAS](BANDAS.md) (`bandas.c`, `TX_FUERA`, `TX_SEGMENTO`). 146–148 MHz, no | hecho |
| 6 m y 4 m | CNAF (UN-100, UN-132) y armónico medido | Bloqueadas (`TX_EQUIPO`) | hecho |
| 70 cm y 1,25 m | Armónicos por medir | Bloqueadas hasta medir (`TX_MEDIR`) | hecho |
| CB, PMR-446, marina, aérea y radiodifusión | CNAF y homologación de equipos | Solo recepción | hecho |
| No cifrar para ocultar el contenido | IET/1311/2013, art. 30.2 | No hay cifrado de voz ni escucha remota | hecho |
| Estaciones automáticas, con condiciones propias | IET/1311/2013, arts. 24 y 25 | No hay digipeater ni repetidor cruzado | hecho |
| No transmitir por algo recibido | Seguridad de la estación | Nada recibido abre la transmisión | hecho |
| Dar el indicativo al empezar, al acabar y cada 10 minutos | IET/1311/2013, art. 29 | Recordatorio en pantalla | **previsto** |
| No transmitir mientras carga | Seguridad del equipo | Bloqueo si la detección por USB-C (PA10) es fiable ([CALIDAD](../CALIDAD.md)) | **previsto** |
| Emisiones no esenciales | EN 301 783 y RED | **Por medir**; −40 dBc solo como referencia ([DESMONTAJES](../DESMONTAJES.md)) | pendiente |

## 6. Propiedad intelectual

- El firmware es GPL-3.0-or-later. El código ajeno se usa con licencias compatibles; las fuentes están en [drivers](../drivers/README.md#fuentes).
- No se suben normas, hojas de datos marcadas como confidenciales, copias de la flash, el parche de SSB del SI4732 ni grabaciones de terceros.

## 7. Pendiente

- Leer el texto consolidado de la Orden IET/1311/2013 y su anexo I (potencias).
- Leer el reglamento de CB-27 vigente.
- Medir las emisiones no esenciales con la norma que corresponda.
- Confirmar con la Jefatura Provincial que la exclusión del anexo I de la RED y el art. 5.6 de la Orden IET/1311/2013 cubren este caso ([CONFORMIDAD](CONFORMIDAD.md)).
