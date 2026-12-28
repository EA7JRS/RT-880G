# Copia de seguridad

Guarda la **flash externa** entera (4 MB): la calibración de fábrica de tu radio, los canales y los ajustes. La calibración es única de cada equipo y no se puede descargar de ningún sitio.

> La herramienta está probada contra una radio simulada, **no con una RT-880G real**. Solo envía órdenes de lectura, así que el riesgo es que no lea, no que borre.

## Hacerla

1. Anota el **número de serie** y la versión de firmware que muestra la radio.
2. Radio con su **firmware de fábrica**, batería cargada y cable de **3,3 V**.
3. Enciéndela normal, **sin pulsar la PTT**, y espera a la pantalla de frecuencias.
4. Cierra cualquier otro programa que use el cable.

```
pip install pyserial
python3 tools/rt880_copia.py puertos
python3 tools/rt880_copia.py leer PUERTO mi-radio
```

`PUERTO` es del estilo de `COM3` en Windows o `/dev/ttyUSB0` en Linux. Son dos lecturas completas, unos 15 minutos en total. **No toques la radio hasta el final.** Conviene apagar antes el GPS y APRS, para que no guarde nada mientras se lee.

Solo sirve si termina en **`COPIA VÁLIDA`**. Guarda la carpeta completa en dos sitios distintos.

| Mensaje | Qué hacer |
|---|---|
| `la radio no contesta` | Revisar puerto y cable; encender sin PTT. En Linux, permiso sobre el puerto (grupo `dialout`) |
| `bloques difieren`, con la calibración igual | La radio guardó algo entre lecturas. Repetir en otra carpeta sin tocarla |
| `la CALIBRACIÓN difiere` | Cable o contacto malo. Repetir; no seguir adelante |
| `no empieza por 9A` | La radio no guarda la calibración donde esperamos. **Parar** y abrir una *issue*, sin adjuntar la copia |

### Si se cae el puerto

En Windows el cable CH340 se suelta a veces a mitad de la lectura («WriteFile failed … Acceso denegado»), o la radio deja de contestar («0 bytes de 1028»). La herramienta vuelve a abrir el puerto y la sesión y sigue en el mismo bloque, hasta 5 veces por lectura. Si pasa a menudo:

- Enchufa el cable directo al ordenador, sin hub ni alargador.
- En el *Administrador de dispositivos*, en cada *Concentrador raíz USB* > *Propiedades* > *Administración de energía*, quita «Permitir que el equipo apague este dispositivo para ahorrar energía».
- En *Opciones de energía* > *Configuración avanzada*, desactiva la *suspensión selectiva de USB*.

Para que no se canse, la lee en sesiones de 512 bloques (casi un minuto), cerrando y abriendo entre ellas.

Si aun así se queda callada y no vuelve, lo leído se guarda en el `.incompleta`. Apágala, quita la batería 10 s, enciéndela normal y sigue en la **misma** carpeta:

```
py tools\rt880_copia.py leer COM3 mi-radio --sigue
```

Sigue desde el último bloque bueno. Las dos lecturas se siguen comparando enteras al final.

## Las copias que hay en internet no sirven en lugar de la tuya

nicsure publica [imágenes de fábrica de la flash externa](https://www.patreon.com/nicsure/posts/rt-880-g-uv98-rt-141763099) de sus propias radios, una de ellas RT-880G (`stock_flashbackup_G.880spi`). Son de **otro equipo**: si incluyen la calibración, cargarlas cambiaría la tuya por la de otra radio, con potencia, frecuencia y squelch descuadrados. Solo como último recurso, si se pierde la propia, y sin confiar después en la potencia ni en la frecuencia.

## Comprobarla

```
python3 tools/rt880_copia.py comprobar mi-radio
```

También dice si están vacías las dos zonas donde guardará el firmware nuevo: `0x0E0000`–`0x0FFFFF` para los VOR y los símbolos APRS y `0x3E0000`–`0x3FFFFF` para los ajustes y mensajes. Con una copia ya hecha basta repetir esta orden; no hace falta volver a leer la radio.

Con `--informe informe.txt` compara además la calibración con la que lea el [diagnóstico](DIAGNOSTICO.md).

## Imagen de fábrica

```
python3 tools/rt880_copia.py imagen archivo.bin
```

Dice si es una de las imágenes 1.12 a 1.16 conocidas. No se incluyen aquí porque son de Radtel. Se sacan de dos sitios:

- **El actualizador oficial de Radtel** (el `.zip` de su web, o el `.exe` de dentro). Lleva el firmware dentro como texto Intel HEX; esta orden lo saca sin ejecutar el programa y lo deja listo para cargar. Mejor el `.zip` tal cual: en Windows el antivirus suele bloquear el `.exe` descomprimido:

```
python3 tools/rt880_copia.py radtel RT-880_Upgrade_V1_16_250915.zip RT-880-V1.16.bin
```

- [RT880-WebSerial-Firmware-Flasher](https://github.com/nicsure/RT880-WebSerial-Firmware-Flasher), de nicsure, versiones 1.14 a 1.16.

Las dos dan la misma imagen: la 1.16 de Radtel son 182 160 bytes desde `0x08002800`, rellenos con ceros hasta los 246 bloques (`eaef215c…16bfc`, comprobado el 2026-12-28).

## Lo que NO contiene

- El firmware ni el cargador del microcontrolador: el protocolo de fábrica no permite leerlos. Por eso hace falta la imagen de fábrica.
- **No hay todavía herramienta propia para restaurar** la flash externa. Ni el diagnóstico ni esta herramienta escriben en ella.

**Contiene datos personales** (indicativo, canales, quizá posición): no se publica ni se adjunta a una *issue*. El repositorio ignora los `.bin`.
