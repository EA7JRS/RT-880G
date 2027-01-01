# Requisitos de calidad

Objetivo de Manuel (2026-12-24): firmware limpio, robusto, seguro, eficiente e intuitivo, con alta calidad en transmisión y recepción. Aquí se traduce a cosas **comprobables**. Los valores «por fijar» salen de medir primero el firmware de fábrica en el mismo equipo: el nuestro debe **igualarlo o mejorarlo**.

## Recepción

Todas las medidas, **sin el cargador conectado**: conmuta a 500 kHz ([ficha 12](drivers/12-alimentacion-carga.md)).

| Requisito | Cómo se mide | Meta |
|---|---|---|
| Sensibilidad FM | dBm para 12 dB SINAD en 145 y 433 MHz | ≥ fábrica (declara −120 dBm en ancho y −119 en estrecho) |
| Sensibilidad FM, criterio ETSI | dBm para 20 dB SINAD psofométrico (EN 300 086, §8.1) | −107 dBm o mejor (+6 dBµV de f.e.m.) |
| Sensibilidad AM aérea | dBm para 10 dB (S+N)/N | ≥ fábrica |
| Ruido propio | RSSI sin antena con pantalla quieta y activa | diferencia ≤ 1 dB |
| Decodificación APRS | [TNC Test CD](pruebas/APRS-TNC-CD.md), por audio y por RF a varios niveles | ≥ fábrica; referencia en PC: 1013 en la pista 1 (981 por el camino del micro) |
| S-meter | error frente a generador, por banda | S9 = −93 dBm (−73 por debajo de 30 MHz), 6 dB por unidad; tolerancia por fijar |

La sensibilidad máxima la pone el hardware. La meta del firmware es **no perder nada** de ella.

## Transmisión

| Requisito | Cómo se mide | Meta |
|---|---|---|
| Error de frecuencia | frecuencímetro o SDR con referencia | por fijar |
| Desviación | en ancho y estrecho | ±3 kHz como máximo en bandas de radioaficionado (IARU FM.1) |
| Potencia | vatímetro y carga | ± por fijar frente a fábrica |
| Armónicos y espurias | analizador con atenuador | cumplir la norma aplicable, nunca peor que fábrica. En 70 cm fábrica es floja: −28,9 dBc [medido por un tercero](DESMONTAJES.md) |
| Fin de TX al soltar la PTT | osciloscopio o SDR | por fijar |
| Desviación de APRS | con los tonos de 1200 y 2200 Hz | uniforme y sin recorte |

## Seguridad y robustez

- Ante cualquier fallo, **primero se apaga el PA**.
- Sin TX mientras se carga por USB-C, si la detección (PA10) resulta fiable. En la base de carga no se detecta: ahí la radio va apagada.
- Bootloader y calibración de fábrica: nunca se escriben.
- Sin memoria dinámica tras el arranque. Todas las esperas tienen límite de tiempo.
- Nada recibido por el aire puede abrir el micrófono, bloquear la radio ni ejecutar órdenes por DTMF.
- Watchdog activo y registro del último fallo.
- Corte de batería en cualquier instante sin pérdida de ajustes.
- Todo lo que llega por el aire o por el cable se considera hostil: longitudes acotadas y pruebas con datos aleatorios (*fuzzing*) en PC.

## Código

- C con `-Wall -Wextra -Werror`, análisis estático y *sanitizers* en las pruebas de PC.
- «El martillo» (`emisora/test/martillo.c`, en `make test`): golpes al azar a toda la emisora, con y sin emisión, con vigilancia de memoria. Tanda larga: `make -C emisora martillo N=2000000 S=5`.
- La lógica se prueba en PC; en `board/` solo queda lo que toca el hardware.
- Lo común va en `aprs-core`, con vectores, idéntico en todos los equipos.
- Presupuesto de flash y RAM vigilado en la CI.
- Cada dato de hardware enlaza con su ficha y su grado de confianza.
- Código de terceros solo con licencia compatible con GPL-3 y conservando su autoría.

«Sin errores» no se puede prometer; sí que **cada error encontrado deja una prueba** que impide que vuelva.

## Puertas

Lo que falta para la primera versión pública, la 1.0.0: [CAMINO-1.0](CAMINO-1.0.md).

| Puerta | Requisito para pasar |
|---|---|
| P0 · Documentación | fichas completas y copia de seguridad hecha |
| P1 · [Diagnóstico solo RX](DIAGNOSTICO.md) (versión 0.0.1) | chips, variante de módem, GPS y PA5 identificados. **Superada** el 2026-12-29 (el módem CMX868 sigue sin probar) |
| P2 · Receptor | medidas de recepción iguales o mejores que fábrica. **En curso** (0.0.6): recepción y silenciador con el LBE-1420; falta la sensibilidad con generador calibrado ([MEDIDA-SINAD](MEDIDA-SINAD.md)) |
| P3 · TX con carga artificial | secuencia segura y todas las medidas de transmisión |
| P4 · Antena | P3 superada, en segmentos autorizados |
