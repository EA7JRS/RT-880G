# 11 · Arranque, carga y recuperación

## Protocolo del bootloader

Puerto serie a **115200 8N1** por el USB-C (el cable hace de conversor: no es USB nativo) [B].

| Paso | Trama |
|---|---|
| Preparar | `39 33 05 10 D3` |
| Borrar | `39 33 05 55 18` |
| Datos | `57` + desplazamiento (2 bytes) + 1024 bytes + suma |
| Final | `39 33 05 EE B1` |

La suma es la de todos los bytes anteriores + `0x52`, módulo 256. En las iRadio UV-98 la constante es 0. Respuesta `06` = correcto [B]. **[A]** Las sumas de las tres órdenes cuadran con esa fórmula.

## Consecuencias

- **El cargador está en los 10 KB de `0x08000000`** de la flash principal (no en la memoria del sistema) y la aplicación empieza en `0x08002800`: el Intel HEX del actualizador de Radtel empieza ahí, y el actualizador resta 10240 a cada dirección [A]. El desplazamiento de las tramas de datos son 16 bits que dan la vuelta: el cargador escribe los bloques en orden.
- **Captura USB de una carga buena del actualizador 1.16** (Wireshark + USBPcap, radio de Manuel, 2026-12-29): primero la radio en modo de carga (PTT pulsada al encender), y luego *Update*. En el cable:
  - preparar `39 33 05 10 D3` **tres veces**, cada una contestada con `06` a los 2 ms (6 ms y 170 ms entre ellas);
  - borrar `39 33 05 55 18` 170 ms después: su `06` tarda **3,3 s**;
  - cada bloque `57`…: su `06` llega a los **115 ms**, y el siguiente sale **200 ms** después de ese `06`;
  - tras el bloque 246 llegan **dos `06`** y no hay trama final (`39 33 05 EE` no se manda);
  - la carga entera, unos 85 s. Un bloque puede contestarse con **`87`** (rechazo): el actualizador lo da por fallido y se empieza de nuevo desde preparar. Ocurrió dos veces (en los bloques 2 y 3) antes de la buena.
  - en la radio en modo de carga **no hay eco** de lo que se envía. Cuando vuelve nuestra propia trama, la radio no está en modo de carga o el cable no hace contacto.
  - en un intento anterior el CH340 **desapareció del USB** a mitad (se volvió a enumerar con otra dirección): es lo que Windows da como «WriteFile failed … Acceso denegado».
  - Lo copia `tools/rt880_carga.py`.
- **No hay cabecera, cifrado ni firma**: se envía el `.bin` tal cual, relleno con `FF` hasta 251 904 bytes (246 bloques). La antigua nota sobre «empaquetado de Radtel» queda resuelta.
- El bootloader **acepta cualquier imagen**. La firma Ed25519 solo protege si la comprueba nuestra herramienta **antes** de enviar. No impide que otro programa cargue otra cosa.
- La orden de preparar ya puede borrar: no se usa como «prueba de conexión».
- fagci observó que el equipo solo arranca la aplicación al recibir los 246 bloques. Tras un corte hay que quitar la alimentación antes de reintentar [C].

## Recuperación

1. **Normal**: encender con la PTT pulsada y volver a cargar la imagen de fábrica [C]. El bootloader no se sobrescribe por esta vía.
2. **Bootloader de fábrica del chip** [A]: el AT32F423 lleva otro cargador en una memoria aparte, que no depende del de Radtel. Se activa con el pin **BOOT0 (pin 60) a nivel alto** al encender y acepta USART1 (PA9/PA10), USART2 (PA2/PA3), USART3 o **USB (PA11 D−, PA12 D+)**. PA11 y PA12 ya van al conector USB-C, así que *podría* funcionar con un cable USB normal: falta comprobar la polaridad de los hilos y localizar BOOT0 en la placa [H]. Permitiría recuperar la radio **aunque se perdiera el bootloader de Radtel**.
3. **Último recurso**: SWD en PA13/PA14, con unos [posibles puntos](../DESMONTAJES.md) junto a la batería, por confirmar. **Quitar la protección de lectura borra toda la flash**, bootloader incluido: no se hace para «sacar una copia».

## Mira el número de serie

Con serie **menor de 300**, la radio podría necesitar la constante 0 de la UV-98 en lugar de `0x52` [C], según lo que Radtel contestó al autor de [nicFW](../NICFW.md). Qué hace el cargador con una suma equivocada no está comprobado.

## ¿RT-880 o RT-880G?

**[A]** Comparadas byte a byte, las imágenes 1.12 de RT-880 y RT-880G solo se distinguen en la «A» del número de versión, y la 1.14 publicada para ambas es el mismo archivo. La 1.16 se publica sin distinguir modelo: es razonable que valga para la G, **pero no consta por escrito**. El ensayo de recuperación lo confirma.

## Antes de la primera carga

- [ ] Número de serie anotado.
- [ ] Copia doble y comparada de la flash externa ([guía](../COPIA.md)).
- [ ] Imagen de fábrica 1.16 guardada y con SHA-256 comprobado (`eaef215c…16bfc`) con `rt880_copia.py imagen`.
- [ ] Ensayo de recuperación con esa **imagen de fábrica**, antes de usar la nuestra.
- [ ] Batería cargada.

## Qué mejoraremos

- Herramienta propia: comprueba firma, tamaño, vector de reset y modelo antes de borrar.
- Compilaciones reproducibles y SHA-256 publicado en cada versión.
- Autodiagnóstico al arrancar: chips presentes, variante de módem y calibración válida.
- Segundo cargador rápido (fagci tarda 8,5 s frente a 33 s): útil para desarrollar, **no para la primera versión**, porque añade un punto de fallo.

## La pila de la aplicación (probado el 2026-12-29)

El cargador de Radtel **no salta** a una aplicación cuya pila inicial (primera palabra de la tabla, en `0x08002800`) sea `0x2000C000`, el final justo de los 48 KB de RAM. Con `0x200099C8` (la de fábrica) o `0x2000BFF8` sí. Lo más probable es que compruebe `pila − 0x20000000 < 48 KB`. Nuestras imágenes arrancan con `0x2000BFF8` (`diag/diag.ld`) y `tools/verify_release.py` rechaza el final justo. Pruebas en `docs/DIAGNOSTICO.md`.
