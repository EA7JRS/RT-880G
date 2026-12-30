# Instalador web

Una página, [`build/instalador.html`](pagina.html), que carga por el cable USB-C **el firmware** y los datos que usa. Se abre con Chrome o Edge en un ordenador y funciona como archivo suelto.

```
make -C instalador        # build/instalador.html, 120 KB
make -C instalador test   # el cable contra el código de la radio
```

> **Sin probar con una radio.** El firmware que contesta al otro lado aún no existe; aquí se prueba con el mismo código (`emisora/src/enlace.c`, `nor.c`, `faros.c`, `satelites.c`) compilado a WebAssembly, sobre una flash simulada.

| | |
|---|---|
| VOR del mundo | van dentro de la página. Al conectar, compara la suma con la de la radio y, si faltan o son otros, los carga solos. «Traer de OurAirports» o «Abrir navaids.csv» los rehace con la lista del día, igual byte a byte que `tools/navaids/vor_flash.py` (España, del AIP de ENAIRE) |
| Símbolos APRS | van dentro de la página y se cargan solos al conectar si faltan o son otros (orden `s`, como los VOR). En la radio van en la flash externa, no en el firmware |
| Satélites | la lista de WAVE-X+ (`SAT_LISTA`, se cambia allí primero): los que se trabajan con una portátil, con bajada, subida, tono y nota; hasta diez. Órbitas de la base de APRS LoRa+ (CelesTrak), de la copia diaria de AMSAT (`nasabare.txt`, rama `webdb` de WAVE-X+) para lo que falte, o de un archivo TLE |
| Firmware | por el cargador de arranque de Radtel (radio encendida con la PTT pulsada), lo mismo que `tools/rt880_carga.py`: preparar ×3, borrar, 246 bloques con su `06` y 0,2 s de pausa; con un `87` empieza otra vez (hasta 5). La suma de la carga se averigua sola: `+0x52` (RT-880G y RT-880) o `+0` (UV-98 y las de serie menor de 300). Solo carga una imagen de fábrica conocida (1.12 a 1.16), una release con su `SHA256SUMS` y su firma Ed25519 (`SHA256SUMS.sig`, comprobada en la página con la clave de `keys/allowed_signers`), o una marcada «compilada por mí»; antes revisa su forma como `verify_release.py` y pide escribir CARGAR. Modelo RT-880G o RT-880 (sin GPS): solo cambia el aviso, porque la RT-880 está sin probar |
| Practicar sin radio | lo mismo, contra la radio simulada |

## Cable

115200 8N1. Las tramas son las del instalador de WAVE-X+: `AB CD`, orden, largo, datos y suma. Están descritas en [`enlace.h`](../emisora/src/enlace.h). Solo hay cuatro órdenes: quién es (`I`), VOR (`v`), símbolos (`s`) y satélites (`u`). Ninguna emite, ni lee o cambia ajustes, mensajes o calibración.

- Lo que llega mal no se contesta y la página lo repite, hasta tres veces y más despacio.
- Los VOR van por sectores y la cabecera la última: si se corta, la radio los da por no cargados y se repite.
- Con la batería baja no escribe. Si la zona tiene datos de otro, no la toca.

## Lo que se ha probado

Firmware, contra un cargador de arranque simulado con las reglas de la [ficha 11](../docs/drivers/11-arranque-carga.md): carga entera con la suma `0x52` y con la `0`, un `87` a mitad (empieza otra vez y acaba), radio apagada, solo eco (no está en modo de carga), imagen corta; y las tramas son byte a byte las de `rt880_carga.py`. La firma, con una clave y un `SHA256SUMS` firmados por `ssh-keygen` en cada prueba. **Sin probar con una radio.**

Datos:

Un cable que pierde y cambia bytes, doce cortes de corriente a mitad de carga, zona ocupada, batería baja, otra radio al otro lado, nadie al otro lado, listas de satélites rotas, y que fuera de nuestras zonas no cambia ni un byte.

## Procedencia

El protocolo y la elección de satélites vienen de WAVE-X+ (GPL-3.0-or-later). Los datos: ver [GUARDADO](../docs/GUARDADO.md#los-vor-del-mundo).
