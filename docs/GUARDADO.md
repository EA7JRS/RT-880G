# Guardar en la flash externa

Código: [`emisora/src/guarda.c`](../emisora/src/guarda.c) y [`emisora/gui/memoria.c`](../emisora/gui/memoria.c). La memoria está descrita en [07-flash-w25q32](drivers/07-flash-w25q32.md). El driver es [`nor.c`](../emisora/src/nor.c). Probado todo contra un chip simulado; **sin probar en la radio**: falta unirlo al SPI de la placa.

## Dónde

En dos zonas: los últimos 128 KB para lo que se guarda (`0x3E0000`–`0x3FFFFF`) y 128 KB para lo que carga el instalador (`0x0E0000`–`0x0FFFFF`, que la fábrica deja vacía; en `0x3D0000` tiene sus voces): [los VOR del mundo](#los-vor-del-mundo) hasta `0x0EFFFF` y los símbolos APRS desde `0x0F0000`. El código no escribe ni borra fuera de ahí, así que la calibración de fábrica queda intacta. El último sector (`0x3FF000`) lleva una marca que dice que la zona es nuestra.

La primera vez, el driver mira esos 128 KB enteros. Si encuentra un solo bit que no es suyo, no escribe nada y avisa: NOT SAVING: FLASH IN USE. Para saberlo antes de cargar el firmware, `rt880_copia.py` dice si esa zona está vacía ([guía](COPIA.md)).

| Qué | Desde | Sectores | Registro | Guardados por vuelta |
|---|---|---|---|---|
| Ajustes y MOB | `0x3E0000` | 8 | 256 B | 128 |
| VFO A y B | `0x3E8000` | 4 | 2 KB | 8 |
| Mensajes | `0x3EC000` | 8 | 4 KB | 8 |
| Satélites, hasta 10 | `0x3F4000` | 3 | 2 KB | 6 |

## Cómo

- Cada registro lleva marca, número de orden, versión, largo y CRC-32. Al encender vale el último que esté entero.
- Los ajustes van por la **versión 6** (25-12-2026: el manipulador de telegrafía y la región de la IARU; 224 de 236 bytes). Los de una versión anterior no se leen: se usan los de fábrica.
- El nuevo va en el hueco siguiente. El anterior no se toca hasta tener el nuevo escrito y releído.
- Los datos se escriben primero y la cabecera al final: un guardado cortado no existe.
- Un sector gastado se salta.
- Lo que se lee se comprueba otra vez: una frecuencia, un modo o un mensaje imposibles no se cargan.

La lista de satélites usa el formato del instalador de WAVE-X+. Solo entra si cuadran la suma de control de cada línea y el número de satélite.

## Los símbolos APRS

Los dibujos de los símbolos de las estaciones (74, de 24 × 24 puntos, sin logotipos de marcas) van en la flash externa, desde `0x0F0000`, y no en el firmware: son 25 KB menos en la flash del AT32. Los hace `tools/gen_simbolos.py` (`emisora/datos/simbolos.dat`, formato en `emisora/src/simb.h`) y el instalador los carga solo al conectar, como los VOR. Sin ellos la radio funciona igual y pone el código del símbolo en un cuadro.

## Los VOR del mundo

3656 emisoras en 58,9 KB: [`emisora/datos/vor.dat`](../emisora/datos/vor.dat), hecho por [`vor_flash.py`](../tools/navaids/vor_flash.py).

- **España: AIP de ENAIRE**, [ENR 4.1](https://aip.enaire.es/AIP/), vigente el 24-12-2026: 87 emisoras, copiadas en [`aip_es.txt`](../tools/navaids/aip_es.txt). Frente a OurAirports corrige la frecuencia de Bilbao, Getafe, Lanzarote aeropuerto y Reus, y añade Castellón, Huesca, Ilerda, Los Rodeos, Málaga norte y Murcia.
- **El resto: OurAirports** (dominio público), `navaids.csv` del 2026-12-25. No es una fuente oficial.
- La variación del AIP va en grados enteros y es la de 2025. Si una emisora sigue alineada con otra más antigua, el radial del GPS diferirá del recibido en unos grados.
- **Sin aclarar:** la página del AIP no indica licencia. Antes de publicar el firmware hay que preguntar a ais@enaire.es.


- Sirven para poner nombre, distancia y radial según el GPS a la emisora que **ya se ha identificado**. Se buscan por frecuencia e identificación, y se descartan a más de 600 km. No hay lista ni menú.
- La zona es aparte y tiene su propia marca. Si está ocupada, no se toca: el VOR funciona sin nombre y los ajustes se guardan igual.
- Se cargan una vez, desde el ordenador, con el [instalador web](../instalador/README.md), que lo hace solo al conectar. La cabecera se escribe al final: una carga cortada no vale y se repite.
- Al encender se comprueba el CRC de todo.

## Cuándo

| Qué | Cuándo |
|---|---|
| Ajustes y MOB | 2 s después del último cambio |
| VFO | 15 s sin tocar la sintonía |
| Mensajes | 5 s sin novedades |

Nunca mientras se transmite ni con la batería baja: espera. Si falla tres veces seguidas, avisa con SAVE FAILED; a las diez, deja de intentarlo hasta que se apague.

Un mensaje que esperaba acuse al apagar vuelve como no confirmado. No se reenvía solo.

## El driver

- Usa solo siete órdenes: leer, estado, identificador, despertar, permiso, programar y borrar 4 KB. No existen en el código las que tocan registros, protegen para siempre o borran el chip.
- Rechaza escribir o borrar fuera de la zona, cruzar una página o tocar la marca.
- Acepta cualquier fabricante, pero solo chips de 4 MB.
- Espera por BUSY, con tope: 50 ms al escribir y 1 s al borrar. Un chip colgado no para la radio.
- Si el MCU se reinicia a mitad de un borrado, espera a que acabe antes de darlo por averiado.
- Relee todo lo que escribe y borra.
- Queda para cuando se pueda ensayar en un chip suelto: la protección por hardware de la calibración.

## Pruebas

Contra el chip simulado, orden a orden: 1500 cortes de corriente, chip lento, colgado, dormido, ausente, protegido, de otro tamaño y con datos ajenos. En ningún caso cambió nada fuera de la zona.


9000 cortes de corriente al azar: siempre queda el registro nuevo o el anterior, enteros. Además, 700 guardados seguidos de cada tipo, sectores gastados y basura de otro firmware.
