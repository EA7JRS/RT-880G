# RT-880G · capa de placa

`board/` separa el núcleo portable (`aprs-core`, probado en PC) del hardware real. La documentación de cada chip está en [`../docs/drivers/`](../docs/drivers/README.md) y es previa al código.

| Driver | Archivos previstos | Ficha | Estado |
|---|---|---|---|
| HAL AT32F423 | `at32f423/`, solo lo necesario de la librería oficial | [01](../docs/drivers/01-mcu-at32f423.md) | documentado |
| BK4819 | `bk4819.*` | [02](../docs/drivers/02-bk4819.md) | documentado |
| Rutas RF y TX | `rf_route.*`, `rf_tx.*`, `calib.*` | [03](../docs/drivers/03-rf-rutas-calibracion.md) | documentado |
| SI4732 | `si4732.*` | [04](../docs/drivers/04-si4732.md) | documentado, falta el reset |
| CMX868 | `cmx868.*` | [05](../docs/drivers/05-cmx868.md) | documentado |
| Pantalla | `st7789.*` | [06](../docs/drivers/06-pantalla-st7789.md) | documentado |
| Flash externa | `w25q.*` | [07](../docs/drivers/07-flash-w25q32.md) | documentado |
| GPS | `gps_uart.*` | [08](../docs/drivers/08-gps.md) | documentado, falta identificar el módulo |
| Teclado, PTT y batería | `keys.*`, `adc.*` | [09](../docs/drivers/09-teclado-ptt-bateria.md) | documentado |
| Audio | `audio.*` | [10](../docs/drivers/10-audio-dsp.md) | **por medir** |
| Carga y firma | `../tools/` | [11](../docs/drivers/11-arranque-carga.md) | documentado |

Orden de desarrollo y condiciones de paso: [`../docs/CALIDAD.md`](../docs/CALIDAD.md).

**Zonas intocables**: bootloader de Radtel y calibración de fábrica.

> ATS-Mini es ESP32/Arduino: referencia de lógica para el SI4732, no un port directo.
