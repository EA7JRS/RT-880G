# Estaciones y mensajes APRS

Código: [`emisora/src`](../emisora/README.md). Probado en el PC, **sin probar en la radio**. Con la TX cerrada, los mensajes esperan (WAITING TX) sin gastar intentos.

## Estaciones
- Hasta 24. Llena, sale la que hace más tiempo que no se oye; las fijadas (PIN), las últimas.
- Una emergencia va siempre la primera, en rojo.
- La misma trama repetida por un digipeater en 30 s no cuenta otra vez, y la estación sigue como DIRECT si se oyó directa.
- Si la trama no trae rumbo ni velocidad, se calculan de dos posiciones y llevan `~` delante. Mismos límites que la app: de 10 s a 30 min y 40 m como mínimo.
- INET: la trajo un iGate desde internet; no se ha oído por radio.

## Mensajes
- Cinco envíos: a los 0, 30, 90, 210 y 510 s. Sin acuse, se da por perdido a los 23 min y medio. Igual que en la app y WAVE-X+.
- Un acuse que llega tarde también vale.
- Todo mensaje con número se confirma, también repetido. Un acuse que no sale en 60 s se descarta: el otro lo volverá a pedir.
- Se entiende el acuse dentro de la respuesta (`{12}34`).
- A grupos y boletines (BLN, ALL, QST, CQ, NWS, SKY, CWA), una vez y sin acuse. La misma línea recibida se enseña una vez cada 30 min.
- Hasta 67 caracteres, sin `{`, `|` ni `~`.
- Orden de salida: acuses, mensajes y baliza. Con canal ocupado, otra vez entre 1 y 5 s después.

## Mensajes repetidos
Un repetido se reconoce por el remitente, el número **y** el texto, durante una hora; sin número, 30 s. Por el número solo, el mensaje nuevo de quien reinicia su equipo y vuelve a numerar se confirma pero no se enseña. Es lo que hacían WAVE-X+ y la app; el tracker miraba solo el texto del último guardado. Correcciones: [wavexplus](https://github.com/EA7JRS/wavexplus/pulls), [APRS-LoRa-Plus](https://github.com/EA7JRS/APRS-LoRa-Plus/pulls) y [APRS-LoRa-Plus-Android](https://github.com/EA7JRS/APRS-LoRa-Plus-Android/pulls), rama `fix/mensaje-repetido`.
