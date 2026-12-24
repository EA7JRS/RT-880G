# Bandas, FM y S-meter

Fuentes: IARU Región 1, *VHF Handbook* 10.03 (febrero de 2026); planes de banda VHF y UHF de la Región 1 (diciembre de 2020); IARU Región 3, R3-004 rev. 2 (septiembre de 2019); [URE, bandas atribuidas](https://www.ure.es/bandas-atribuidas/) (página de junio de 2024); CNAF 2026 (BOE-A-2026-15661).

**Orden de prioridad:** ley nacional → plan IARU de la región → costumbre local. Si las hojas de 2020 y el manual de 2026 difieren, vale el manual.

## Segmentos de TX en España

Contrastados con el **CNAF vigente**: [Orden TDF/732/2026](https://www.boe.es/buscar/act.php?id=BOE-A-2026-15661), de 10 de julio, en vigor desde el 18 de julio de 2026, que deroga la ETD/1449/2021. Las tablas del PDF son imágenes: las filas de abajo se han leído en la propia página, no solo por OCR.

La TX queda **bloqueada fuera de estos segmentos**.

| Banda | Segmento | Categoría | CNAF | ¿TX en esta radio? |
|---|---|---|---|---|
| 10 m | 28,0–29,7 MHz | primaria | pág. 125 | sí; FM solo en sus segmentos. Excluir balizas, 29,3–29,51 (satélites) y 29,51–29,52 (guarda) |
| 6 m | 50,0–52,0 MHz | primaria hasta 50,5 y secundaria el resto (5.166A) | pág. 129, UN-100 | **bloqueada**: no transmite, solo sale el armónico |
| 4 m | 70,150–70,250 MHz | secundaria | pág. 130, UN-132 | **bloqueada**: 2.º armónico a −1,7 dBc |
| 2 m | 144–146 MHz | primaria, también por satélite | pág. 134 | sí; sin FM en 144,0–144,5 |
| 70 cm | 430–440 MHz | primaria, compartida con radiolocalización | pág. 146 | **tras medir**: 2.º armónico a −28,9 dBc en una 880. Sin FM en 432,0–432,5. Satélite solo en 435–438 (5.282) |

- Fábrica solo declara TX en 18–32, 136–174 y 400–520 MHz ([manual](../MANUAL-FABRICA.md)), y las [medidas de un tercero](../DESMONTAJES.md) confirman que 6 m y 4 m no son utilizables.
- 6 m: sin causar interferencia a la televisión de países vecinos ni reclamar protección frente a ella (UN-100).
- 146–148 MHz es del servicio fijo y móvil en España: la radio puede emitir ahí, el firmware **no** lo permitirá.
- 433,05–434,79 MHz es también banda ICM: hay que aceptar esas interferencias. La comparten dispositivos de corto alcance de hasta 10 mW (UN-30).

### Solo recepción

| Banda | Motivo |
|---|---|
| CB, 26,960–27,410 MHz | exige equipo conforme con EN 300 433 y 4 W en FM/AM (UN-3). La radio daría la frecuencia, pero no está homologada |
| PMR-446, 446,0–446,2 MHz | exige antena incorporada y 500 mW p.r.a. (UN-110) |
| Marina, 156–162 MHz | servicio móvil marítimo. Tener MMSI o licencia no homologa el equipo |
| Aérea, 117,975–137 MHz | servicio aeronáutico |

Frecuencias de socorro para la escucha: 121,5 MHz (aérea), 156,8 MHz (canal 16) y 156,525 MHz (canal 70, LSD); canal 9 de CB, 27,065 MHz.

### Reglamento de radioaficionados

[Orden IET/1311/2013](https://boe.es/boe/dias/2013/07/12/pdfs/BOE-A-2013-7624.pdf), leída en su texto original de 2013: **falta revisar el consolidado**, actualizado en 2015.

- Indicativo al empezar y al acabar, y al menos cada 10 minutos (art. 29) → recordatorio en pantalla.
- Prohibido codificar para ocultar el significado (art. 30.2) → sin cifrado de voz.
- Repetidores y balizas son estaciones automáticas desatendidas, con condiciones propias (arts. 24 y 25) → repetidor cruzado y digipeater apagados de serie.
- Se permiten equipos de construcción propia, total o parcial, bajo la responsabilidad del radioaficionado y cumpliendo el anexo I (art. 5.6).
- La tabla de potencias del anexo I no se pudo leer con seguridad y no se copia aquí.

Esto es documentación técnica del proyecto, no asesoramiento jurídico.

## Frecuencias APRS

| Uso | Frecuencia | Fuente |
|---|---|---|
| Región 1 | 144,800 MHz | IARU R1 |
| Región 1, 70 cm | 432,500 MHz | IARU R1, «nueva frecuencia APRS» |
| Satélites | 145,825 MHz | IARU R3 |
| Región 3, sugerida | 144,800 MHz | IARU R3 |
| Región 3, uso real en varios países | 144,390 y 144,640 MHz | IARU R3 |

- La Región 1 adoptó el paradigma **New n-N**: solo `WIDEn-N`, con N mínimo.
- El cambio de frecuencia según la posición GPS se **propone**, no se aplica solo.

## Referencias habituales, Región 1

| Frecuencia | Uso |
|---|---|
| 145,500 / 433,500 | llamada FM |
| 145,375 / 433,450 | llamada voz digital |
| 145,200 y 145,800 | naves tripuladas (ISS) |
| 145,800–146,000 y 435–438 | satélites |
| 144,975–145,194 / 145,575–145,7935 | entrada / salida de repetidores (−600 kHz) |
| 431,050–431,9875 / 438,650–439,5875 | entrada / salida, separación de 7,6 MHz |
| 144,400–144,490 y 432,400–432,490 | **balizas: nunca transmitir** |

LoRa: el manual admite datos de hasta 125 kHz en el tramo todo modo de 433,6–434 MHz. Interesa al resto del ecosistema, no a esta radio.

## FM (recomendaciones FM.1 y FM.2 de la Región 1)

| Parámetro | Valor |
|---|---|
| Desviación máxima | ±3 kHz (12K0F3E) |
| Audio | 300–3000 Hz, 12 dB/octava fuera |
| Énfasis | +6 dB/octava en TX, −6 en RX |
| CTCSS | 35 tonos de la tabla, ±1 % |
| Acceso alternativo | 1750 Hz |
| DTMF | 65–105 ms por tono, pausa ≥ 200 ms, ±1,5 % |

CTCSS (Hz): 67,0 · 71,9 · 74,4 · 77,0 · 79,7 · 82,5 · 85,4 · 88,5 · 91,5 · 94,8 · 100,0 · 103,5 · 107,2 · 110,9 · 114,8 · 118,8 · 123,0 · 127,3 · 131,8 · 141,3 · 146,2 · 151,4 · 156,7 · 162,2 · 167,9 · 173,8 · 179,9 · 186,2 · 203,5 · 210,7 · 218,1 · 225,7 · 233,6 · 241,8 · 250,3

## S-meter

| | Por debajo de 30 MHz | Por encima de 30 MHz |
|---|---|---|
| S9 | −73 dBm | −93 dBm |
| Paso | 6 dB por unidad | 6 dB por unidad |
| S1 | −121 dBm | −141 dBm |

Detección de casi pico, ataque de 10 ± 2 ms y caída de 500 ms o más. En VHF, el ruido térmico ya marca alrededor de S3 en 12 kHz: **un S-meter correcto no baja a cero**.

El ataque de 10 ms obliga a leer el RSSI unas 200 veces por segundo, sin interferir con la pantalla.

## Localizador

El manual pide verificar toda implementación con seis casos. `aprs-core` fallaba uno (+180° exactos: `RJ90xa` en lugar de `AJ00aa`); corregido el 24 de diciembre de 2026, con los casos en `vectors/locator.csv`, también en el tracker, la Display, WAVE-X+, la app Android y sat-aprs. El manual recomienda mayúsculas (`JN18DU`) y aceptar cualquier combinación al leer.
