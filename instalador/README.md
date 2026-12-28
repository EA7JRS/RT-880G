# Instalador web

Una página, [`build/instalador.html`](pagina.html), que carga por el cable USB-C los datos que usa el firmware. Se abre con Chrome o Edge en un ordenador y funciona como archivo suelto.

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
| Firmware | todavía no hay ninguno |
| Practicar sin radio | lo mismo, contra la radio simulada |

## Cable

115200 8N1. Las tramas son las del instalador de WAVE-X+: `AB CD`, orden, largo, datos y suma. Están descritas en [`enlace.h`](../emisora/src/enlace.h). Solo hay cuatro órdenes: quién es (`I`), VOR (`v`), símbolos (`s`) y satélites (`u`). Ninguna emite, ni lee o cambia ajustes, mensajes o calibración.

- Lo que llega mal no se contesta y la página lo repite, hasta tres veces y más despacio.
- Los VOR van por sectores y la cabecera la última: si se corta, la radio los da por no cargados y se repite.
- Con la batería baja no escribe. Si la zona tiene datos de otro, no la toca.

## Lo que se ha probado

Un cable que pierde y cambia bytes, doce cortes de corriente a mitad de carga, zona ocupada, batería baja, otra radio al otro lado, nadie al otro lado, listas de satélites rotas, y que fuera de nuestras zonas no cambia ni un byte.

## Procedencia

El protocolo y la elección de satélites vienen de WAVE-X+ (GPL-3.0-or-later). Los datos: ver [GUARDADO](../docs/GUARDADO.md#los-vor-del-mundo).
