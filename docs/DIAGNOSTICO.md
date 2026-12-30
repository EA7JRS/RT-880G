# Diagnóstico solo de recepción

> Desde la **0.0.1** ([notas](releases/v0.0.1.md)); sigue en la 0.0.4. **Probado en la radio de Manuel el 2026-12-29** ([COMPROBACIONES](COMPROBACIONES.md)). No cargar hasta completar la lista de abajo.

Programa pequeño (`diag/`, 13 KB) que sustituye temporalmente al firmware de fábrica, dice qué lleva dentro la radio y **no puede transmitir**. Es la puerta P1 de [CALIDAD](CALIDAD.md).

## Antes de cargarlo

- [x] Copia **doble y comparada** de la flash externa, hecha con el firmware de fábrica ([guía](COPIA.md)): `mi-radio-2`, 2026-12-28.
- [x] Imagen de fábrica 1.16 guardada y comprobada con `rt880_copia.py radtel` (`eaef215c…16bfc`).
- [x] Ensayo de recuperación: la radio, sin arrancar, volvió con el actualizador de Radtel (2026-12-29).
- [ ] Cable de **3,3 V** y batería cargada.
- [ ] Antena quitada y **carga artificial de 50 Ω** puesta en el primer encendido, por si la placa no fuera como la documentada.

## Cargar

La imagen sale de cada compilación de `main` en GitHub (*Actions* > *CI* > la última ejecución > *Artifacts* > `rt880g-diag`, con su `.sha256`) o, cuando haya release, de la release con `SHA256SUMS` y su firma.

```
py tools\rt880_carga.py cargar COM3 rt880g-diag.bin --sin-firma
py tools\rt880_carga.py cargar COM3 rt880g-diag-0.0.1.bin --sumas SHA256SUMS --firma SHA256SUMS.sig
```

`rt880_carga.py` comprueba la forma de la imagen (246 bloques, pila en la RAM, arranque desde `0x08002800` en modo Thumb), dice su SHA-256 para compararlo con el de la compilación y pide escribir `CARGAR`. Antes, como dice el actualizador de Radtel: cable puesto, mantener la PTT pulsada y encender la radio; ya en modo de carga, escribir `CARGAR`. Hace lo mismo que el actualizador, con sus tiempos (ficha 11), y si un bloque se rechaza (`87`) empieza de nuevo, hasta 3 veces. El cargador de Radtel no comprueba nada. El informe dice la versión en la primera línea (`version=0.0.1`).

Para volver a fábrica, lo mismo con la 1.16 (`rt880_copia.py radtel` la saca del actualizador), o el propio actualizador de Radtel. El diagnóstico no toca el cargador, ni la calibración, ni la flash externa. Si una carga se corta, la radio no arranca, pero el cargador sigue: quitar la batería, encender con la PTT pulsada y repetir.

## Qué averigua

| Línea del informe | Qué significa |
|---|---|
| `bk_a_presente`, `bk_b_presente` | Cada BK4819 acepta y devuelve un dato |
| `bk_a_apagado`, `bk_b_apagado` | Releído: PA y transmisión a cero |
| `pb4`, `modem` | `bajo` / `CMX868`: módem conocido. `alto` / `otro_modem`: la variante sin soporte; sus líneas no se tocan |
| `si4732` | Responde, con su versión: se espera `si4732_pn=32` y `si4732_fw=1.0` |
| `flash_id`, `calibracion` | Modelo de flash y marca de la calibración |
| `flash_estado` | Los tres registros de la flash: protecciones y modo |
| `flash_zona_segura` | `vacia`, o `CON_DATOS` con su suma: esa zona **no** está en la copia por cable |
| `calibracion_crc32` | Suma de los 4096 primeros bytes, para compararla con la copia |
| `gps…` | Velocidad, constelaciones y satélites. **No muestra la posición** |
| `bateria_adc`, `lateral`, `ptt` | Lecturas directas |
| `bloqueos` | Órdenes prohibidas detenidas. Debe ser **0** |

Al terminar dibuja ocho barras **verticales**: blanco, amarillo, cian, verde, magenta, rojo, azul y negro, de izquierda a derecha, con un cuadrado rojo arriba a la izquierda. La primera versión que arrancó (2026-12-29) las sacaba tumbadas y con el rojo y el azul cambiados; desde entonces la pantalla va en vertical (`0x36` = `0x00`), y así salen bien (confirmado el mismo día). Si salen en otro orden, invertidas o giradas, la radio lleva otro panel: una foto basta. La luz del teclado parpadea cada medio segundo mientras el programa vive.

Comparar la calibración con la copia:

```
python3 tools/rt880_copia.py comprobar mi-radio --informe informe.txt
```

## Uso

```
pip install pyserial
python3 tools/rt880_diag.py informe PUERTO -o informe.txt
python3 tools/rt880_diag.py orden PUERTO K          # teclas, 20 s
```

También vale cualquier terminal a 115200 8N1; `?` muestra las órdenes.

## La prueba de PA5

Decide si habrá filtros, CW, SAME, VOR y EPIRB ([ficha 10](drivers/10-audio-dsp.md)). Hace falta un generador o un equipo que emita a muy baja potencia hacia una carga, **nunca conectado directamente a la entrada de la radio sin atenuador**.

| Captura | Señal | Órdenes |
|---|---|---|
| Silencio | ninguna | `F145500000 Z0 P0` |
| Portadora | sin modular | `F145500000 P0` |
| Tonos | FM con 300, 1000 y 2500 Hz | `F145500000 P0` en cada uno |

```
python3 tools/rt880_diag.py orden PUERTO F145500000 A1 P0 -o tono1000.txt
python3 tools/rt880_diag.py pa5 tono1000.txt --tono 1000 --wav tono1000.wav
```

`A1` enciende el altavoz: así se confirma de oído que el tono se recibe. Si la media cae cerca de 0 o de 4095, repetir con `P1` y `P2`, que intentan polarizar la entrada con las resistencias internas. No está confirmado que el MCU las mantenga en modo analógico.

## El audio plano del chip (APRS)

La orden `N1` quita en el BK4819 los filtros de audio de recepción y el desénfasis (`0x2B` = `0xC700`); `N0` los repone (`0xC000`), igual que cualquier `F`. Para ver cuánto cambia de verdad no hace falta generador: el soplido de un canal vacío trae todas las frecuencias.

1. Volumen **bajo**, y sin tocarlo durante la prueba. Una frecuencia **sin señal**.
2. ```
   py tools\rt880_diag.py plano COM3 --hz 145500000 -o plano.txt
   ```
3. Da lo que sube cada frecuencia y, al final, **2200 Hz respecto a 1200 Hz**. Se esperan unos **+5 o +6 dB** (simulado). Menos de 3: el chip no hace lo que dice su manual, y hay que mandar `plano.txt`.

La cifra es orientativa: a 8000 muestras por segundo, parte del soplido de más de 4 kHz se pliega sobre lo que se mide.

## Si no da señales de vida: el faro

El faro (`diag/faro/faro.c`) solo enciende y apaga, alternadas, la luz del teclado (PA9) y la de la pantalla (PA4). En la radio de Manuel (2026-12-29):

| Imagen | Tabla de vectores | Pila | Resultado |
|---|---|---|---|
| faro de la 0.0.1 (antes de este arreglo) | nuestra | `0x2000C000` | nada |
| `faro_fabrica.py` (detrás de la 1.16) | de fábrica | `0x200099C8` | parpadean alternadas |
| `rt880g-faro-pila.bin` | nuestra | `0x200099C8` | parpadean alternadas |
| `rt880g-faro.bin` | nuestra | `0x2000BFF8` | por probar |

**El cargador de Radtel no arranca una aplicación con la pila en `0x2000C000`**, el final justo de los 48 KB, aunque sea una pila válida para el chip. Seguramente comprueba `pila − 0x20000000 < 48 KB`, como los ejemplos de cargador de Artery. Por eso el diagnóstico y el faro arrancan ahora con la pila 8 bytes por debajo (`0x2000BFF8`; `diag/diag.ld`), y `verify_release` y `rt880_carga` rechazan una imagen con la pila en el final justo o sin alinear a 8. PA9 y PA4 son las luces, y el reloj de arranque basta para el faro.

## Por qué no puede transmitir

1. Las primeras instrucciones cierran las puertas de TX: PC15, PB11, PB7 y PC3.
2. Los dos BK4819 quedan apagados unos 10 ms después de iniciarse el programa (estimado en la emulación), aunque arranquen en transmisión.
3. Toda escritura pasa por `diag/src/policy.c`, que solo admite valores de recepción. No hay código de TX, ni de escritura o borrado de flash. La PTT solo se lee.
4. Un fallo del programa vuelve a cerrar las puertas. Un bloqueo reinicia por watchdog.

**Lo que esto no demuestra:** que la placa 880G esté cableada como la documentación, ni lo que ocurre mientras corre el cargador de Radtel, antes de nuestro programa.

## Compilar y probar

```
make -C diag test            # PC con sanitizers, emulación del .bin y herramienta
make -C diag VER=0.0.1       # la imagen de la release, byte a byte
python3 tools/test_verify_release.py
sh diag/test/mutantes.sh     # estropea el firmware a propósito y exige que se detecte
```

La emulación ejecuta el binario **real** contra chips simulados y vigila los cables: BK4819 emisores al arrancar, placa sin chips, PB4 en sus tres estados y 300 órdenes al azar. `tools/check_regs.py` compara las direcciones con el SVD del fabricante. Los chips simulados siguen nuestras fichas: si una ficha está mal, la prueba no lo ve.
