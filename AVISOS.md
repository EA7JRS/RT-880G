<!-- Copyright (C) 2026 Manuel - EA7JRS · SPDX-License-Identifier: GPL-3.0-or-later -->
# Avisos de terceros

Lo que lleva de otros el firmware de la RT-880G de EA7JRS y su instalador, y con qué licencia. El conjunto se distribuye con **GPL-3.0-or-later** ([`LICENSE`](LICENSE)); el código fuente completo está en https://github.com/EA7JRS/RT-880G, en la etiqueta de cada versión. Cada release adjunta este archivo con los textos completos de las licencias (`AVISOS-vX.Y.Z.txt`).

| Qué | De quién | Licencia | Dónde |
|---|---|---|---|
| Núcleo de señal, APRS, GPS, satélites y radio | [WAVE-X+](https://github.com/EA7JRS/wavexplus), Manuel - EA7JRS, a partir de [WaveX DM-32](https://github.com/uv32-wavex/wavex-dm32), de sus autores | GPL-3.0-or-later | `core/wavexplus` |
| Partes del decodificador de APRS | [Dire Wolf](https://github.com/wb2osz/direwolf), John Langner, WB2OSZ | GPL-2.0-or-later | según el aviso de cada archivo |
| Secuencias de reloj, BK4819 y pantalla | [RT880-UV98-Rust-Firmware](https://github.com/YaziAranea/RT880-UV98-Rust-Firmware), YaziAranea y colaboradores | MIT, abajo | `diag/src` |
| Letra Barlow Condensed | The Barlow Project Authors | SIL OFL 1.1 | [texto](tools/fuentes/OFL-Barlow.txt) |
| Letra Share Tech Mono | Carrois Type Design | SIL OFL 1.1 | [texto](tools/fuentes/OFL-ShareTechMono.txt) |
| Símbolos APRS (74, sin logotipos) | [hessu/aprs-symbols](https://github.com/hessu/aprs-symbols), Heikki Hannikainen, OH7LZB, y otros | la de cada símbolo | [detalle](tools/fuentes/COPYRIGHT-simbolos.md) |
| VOR del mundo | [OurAirports](https://ourairports.com/data/) | dominio público | `emisora/datos/vor.dat` |
| VOR de España (87) | Origen de los datos: ENAIRE, AIP España, ENR 4.1, vigente el 24-12-2026 | información pública, abajo | `tools/navaids/aip_es.txt` |

Del firmware de fábrica de Radtel no se copia ni se distribuye nada. Proyecto independiente, sin relación con Radtel, Beken, Artery ni Skyworks; las marcas son de sus dueños.

## Datos del AIP España

El AIP es información pública, de consulta y descarga gratuitas ([GEN 3.1](https://aip.enaire.es/AIP/)). No trae licencia propia. Se usan solo 87 registros (identificación, nombre, frecuencia, posición y variación), con las condiciones generales de reutilización de la información del sector público estatal (Ley 37/2007 y artículo 7 del Real Decreto 1495/2011): se cita la fuente y su fecha, y no se cambia su sentido. ENAIRE no participa en este proyecto, ni lo patrocina ni lo apoya. Manda el AIP vigente, no esta copia: no sirve para navegar.

## MIT, RT880-UV98-Rust-Firmware

```
MIT License

Copyright (c) 2026 YaziAranea and contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

This license covers original project code and documentation. Separately
licensed third-party files and dependencies retain their licenses; see
THIRD-PARTY-NOTICES.md.
```
