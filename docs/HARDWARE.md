# RT-880G · hardware

- **MCU**: Artery AT32F423 (ARM Cortex-M4 @ 150 MHz; toolchain GCC tipo STM32). Carga de `.bin` por USB (cable de programación) respetando la cabecera/empaquetado del gestor de arranque de Radtel.
- **Radio FM**: Beken BK4819 (TX/RX analógico, SPI).
- **Receptor DSP**: Silicon Labs SI4732 (AM/SSB/LSB/USB, onda corta, banda aérea AM, VOR, RDS/EON en FM comercial; I2C).
- **Pantalla**: TFT color 2,4″ (~320×240, SPI).
- **Placa secundaria**: GPS + decodificador APRS, enlazada al MCU por bus interno.

## Retos / zonas intocables
- **Doble placa**: el MCU dialoga con la secundaria (SI4732/GPS/APRS) por bus interno; prioridad clara en el planificador.
- **Teclas laterales por ADC**: comparten líneas analógicas con la RX de datos APRS → prioridad por software para no bloquear el teclado mientras decodifica.
- **Bricking**: NO sobrescribir el bootloader ni la calibración de fábrica (potencia, squelch, frecuencia de referencia). Si se corrompe, recuperación por SWD (documentar pines). El `tools/` de firma/empaquetado nunca toca esas regiones.
- **Pinmap**: partir de la ingeniería inversa de la comunidad (nicsure, RT-880/880G: GPIO, SPI, I2C) + verificación en el equipo real antes de emitir.
