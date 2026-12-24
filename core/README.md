# core/ — núcleo compartido

Código C puro, sin dependencias de hardware, **idéntico al del resto del ecosistema** (fuente única de verdad, por submódulo). Compila y se prueba en PC con `make test`. Aquí NO va nada específico de la placa (eso en `board/`).

Módulos: APRS (normas), filtros/DSP, CW, CAT, S-meter, geodesia/WMM, astro/propagación. Reglas y vectores de prueba comunes a tracker, iGate, DM-32/WAVE-X+, app y sat-aprs.
