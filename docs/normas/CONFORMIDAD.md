<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Qué documentación hace falta

Qué papeles pide la norma según lo que se haga con este firmware. Consultado el 2027-01-01. Es documentación técnica del proyecto, **no asesoramiento jurídico**: lo marcado «confirmar» se pregunta a la Jefatura Provincial de Inspección de Telecomunicaciones o a un laboratorio.

| Caso | Qué hay que aportar |
|---|---|
| **A.** Usarlo en una radio propia | Nada por adelantado. Conviene tener la carpeta del apartado 1 |
| **B.** Publicarlo gratis, con licencia GPL | No hay marcado CE del archivo. Las notas y avisos del apartado 2 |
| **C.** Vender radios que lo lleven, en la UE | Todo lo de un fabricante: apartado 3 |
| **D.** Vender radios que lo lleven, en EE. UU. | Apartado 4 |

## 1. Uso propio

- **RED, anexo I, punto 1:** queda fuera el equipo «modificado por radioaficionados y para uso de radioaficionados», que no se considera comercializado. Encaja con cambiar el firmware de la radio propia. **Confirmar** con la Jefatura.
- **Orden IET/1311/2013, art. 5.6:** el equipo total o parcialmente de construcción propia se usa sin autorización previa, bajo la responsabilidad del radioaficionado, si cumple el anexo I. Que una radio comercial con otro firmware sea «parcialmente de construcción propia»: **confirmar**.
- **Ley 11/2022, General de Telecomunicaciones** (texto de 27-12-2025): la norma de equipos puede dejar fuera del marcado los de aficionado hechos por el propio usuario **y que no estén a la venta** (art. 80.2). Cuadra con lo anterior, y marca el límite: vender la radio es el caso 3.
- **Escuchar:** interceptar sin autorización comunicaciones no destinadas al público, y divulgar su contenido, es infracción muy grave (art. 106.15; también el art. 17 del Reglamento de Radiocomunicaciones). El firmware no graba audio, y el manual lo avisa. Lo mismo vale para los mensajes ACARS, que la radio enseña y saca por el cable: la pantalla lo recuerda (*DO NOT SHARE*).
- **Emitir:** sin autorización o fuera de lo autorizado, infracción leve (art. 108, hasta 100.000 €) o más, y puede llevar el precinto o la incautación del equipo (art. 109).
- **Opcional (mismo artículo de la Orden):** presentarlo en la Jefatura con una memoria; si pasa las pruebas, da una autorización individual.

**La carpeta**, que sirve también de memoria para la Jefatura:

| Documento | Dónde está | Estado |
|---|---|---|
| Diagrama de bloques y descripción del funcionamiento | [HARDWARE](../HARDWARE.md), [ARQUITECTURA](../ARQUITECTURA.md), [drivers](../drivers/README.md) | hecho, repartido |
| Esquemas eléctricos | son de Radtel: no se publican aquí | pedirlos o usar los propios |
| Bandas y potencias en las que puede emitir | [BANDAS](BANDAS.md) | hecho |
| Medidas de potencia, armónicos y desviación en 2 m y 70 cm | [PLAN-RF](../pruebas/PLAN-RF.md), con el LiteVNA 67, el tinySA y los atenuadores | **pendiente** |
| Versión exacta del firmware y su SHA-256 | la release | al publicar |
| Manual y declaración CE originales de Radtel | Manuel | guardar copia |

## 2. Publicar el firmware gratis

- El marcado CE es del **equipo**, no del archivo. El firmware no puede decir «CE» ni «homologado», y el de Radtel solo vale con el firmware de Radtel.
- **Reglamento de Ciberresiliencia (UE) 2024/2847:** el software libre sin actividad comercial queda fuera, también el de una persona física. Un enlace de donativos no lo cambia por sí solo; cobrar por el firmware o por funciones, sí. Se aplica entero desde el 11-12-2027.
- Cargar el firmware en radios ajenas **cobrando**, o vender radios con él, ya es el caso C.

Qué acompaña a la release: licencia y código fuente, notas de versión, SHA-256 y firma, manual, bandas de emisión permitidas, límites conocidos (filtros externos: [ESPURIAS](ESPURIAS.md)), y el aviso de que no está homologado y de que responde quien lo usa. El aviso está en el manual y en el borrador de las [notas de la 1.0.0](../releases/v1.0.0.md).

## 3. Vender radios en la UE (RED 2014/53/UE)

Quien modifica un equipo ya comercializado de forma que pueda afectar a su conformidad, o lo vende con su marca, pasa a ser el **fabricante** (art. 14). Entonces:

| Documento | Qué lleva |
|---|---|
| **Documentación técnica** (anexo V) | descripción con fotos por fuera y por dentro; versiones de firmware que afectan a la conformidad; instrucciones; planos y esquemas explicados; lista de normas aplicadas; cálculos; **informes de ensayo**; copia de la declaración |
| **Análisis de riesgos** | parte del procedimiento elegido; el laboratorio lo pide primero |
| **Declaración UE de conformidad** (anexo VI) | modelo y número de serie, fabricante, directivas y normas con versión y fecha, accesorios y software, firma |
| **Con cada radio** | instrucciones y seguridad en español, bandas y potencia máxima, la declaración (o la abreviada con enlace), marca, modelo, serie y dirección postal |
| **Archivo** | todo, 10 años desde la última puesta en el mercado |

Informes de ensayo:

| Requisito | Norma | Con qué se adelanta aquí |
|---|---|---|
| Espectro (3.2) | EN 301 783 V2.1.1: potencia, emisiones no deseadas conducidas y de la caja, sensibilidad, selectividad de canal adyacente e inmunidad conducida | LiteVNA, tinySA y RSPdx-R2: orientan, **no valen** como informe |
| Compatibilidad (3.1 b) | EN 301 489-1 y -15 | no se puede en casa |
| Seguridad (3.1 a) | EN IEC 62368-1, con la batería y el cargador | no |
| Exposición, SAR (3.1 a) | EN 50566 | no |
| Ciberseguridad (3.3 d, e, f) | Reglamento delegado 2022/30, hasta el 11-12-2027 | solo si la radio se conecta a internet; esta no |
| Otras | RoHS, RAEE y baterías | declaraciones de los proveedores |

Con las normas armonizadas aplicadas **enteras** basta el control interno (anexo II). Si alguna no se aplica, o solo en parte, el artículo 3.2 exige un **organismo notificado** (anexos III o IV). La radio de fábrica ya da armónicos altos en 70 cm y HF ([ESPURIAS](ESPURIAS.md)): sin filtro dentro, no pasaría.

## 4. Vender radios en EE. UU.

- El transmisor solo de aficionado no lleva certificación; responde el operador. Los límites: 47 CFR 97.307.
- El **receptor** sí: parte 15. Un receptor de escaneo pide **certificación**, no basta la declaración del proveedor (15.101).
- **Telefonía móvil (15.121):** el receptor de escaneo no puede recibir las bandas celulares de 824–849 y 869–894 MHz ni modificarse para ello, y hacerlo cuenta como fabricar. Esta radio sintoniza desde 840 MHz, como la de fábrica, y **nuestro firmware también**: una versión para EE. UU. tendría que cerrarlas.
- Papeles: informe de ensayos de la parte 15B, solicitud de certificación con fotos, esquemas, manual y etiqueta, y evaluación de exposición a RF (1.1307 y 2.1093).

## 5. Sobre el resumen de ensayos que aportó Manuel (2027-01-01)

Es bueno como índice. Tres cosas que corregir:

- **El bloqueo de bandas no es un ensayo de la EN 301 783.** La norma no lo pide; limitar la emisión viene del uso del espectro (CNAF). Tampoco fija un máximo de potencia, solo cómo medirla.
- **97.307(e), 40 o 60 dB:** solo entre 30 y 225 MHz. Hasta 25 W son 40 dB y no más de 25 µW. Por encima de 225 MHz, como en 70 cm, ese párrafo no da cifra.
- **La EN 301 489 es compatibilidad electromagnética**, no el ensayo del receptor: la sensibilidad y la selectividad están en la EN 301 783.

Fuentes: [RED](https://eur-lex.europa.eu/legal-content/ES/TXT/?uri=CELEX:32014L0053), [EN 301 783](https://www.etsi.org/deliver/etsi_en/301700_301799/301783/02.01.01_60/en_301783v020101p.pdf), [Orden IET/1311/2013](https://www.boe.es/buscar/act.php?id=BOE-A-2013-7624), [47 CFR 97.307](https://www.ecfr.gov/current/title-47/chapter-I/subchapter-D/part-97/subpart-D/section-97.307), [47 CFR 15.101](https://www.ecfr.gov/current/title-47/chapter-I/subchapter-A/part-15/subpart-B/section-15.101).
