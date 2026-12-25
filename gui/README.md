# RT-880G · interfaz gráfica

Tema táctico del ecosistema (oscuro #131A22, verde, cian, ámbar, Share Tech Mono), S-meter y brújula idénticos al resto. Botones y teclas **iguales a los de la app Android** (ver `../docs/mockups/app-android-compass-botones.jpg`).

El código y las capturas están en [`emisora`](../emisora/README.md).

## Pantallas principales (vista previa aprobada)
1. **Operación**: doble VFO A/B, frecuencia grande, fila de modos FM/AM/LSB/USB/CW/APRS, banda, VFO/MR, S-meter.
2. **Menú táctico**: páginas [F] (APRS · RADIO · NAV · SISTEMA) con mosaico de funciones: satélite+Doppler, VOR, SAME, EPIRB 406, DSC/LSD, aviación, marina, brújula GPS.
3. **Receptor DSP (SI4732)**: mini-bandscope + sintonía para SSB/AM/onda corta y radio comercial FM con RDS/EON. Aire, mar y VOR van por el BK4819: la pantalla puede ser la misma, pero no el receptor.

## Botones / teclas (canónicos, como la app)
- **Tecla [F]** + 4 teclas programables (asignación manteniendo pulsada una tecla de menú).
- Fila inferior: **F · BCN · MSG · S.LIST · MAP**.
- **DISP** con sub-pestañas: Compass · GPS · Altitude · Clock; conmutador **N-UP / HDG-UP**.
- Objetivos de la brújula: **MY · STN · SAT · ROTOR**.

## Menú de ajustes
Agrupado por categorías y **ordenado alfabéticamente** (grupos y, dentro de cada grupo, sus ítems), con **búsqueda rápida** por texto. About sin QR de donativo (decisión 2026-12-24).
