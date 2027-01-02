# User manual · EA7JRS firmware for the Radtel RT-880G

`Copyright (C) 2026 Manuel - EA7JRS` · GPL-3.0-or-later · [Versión en español](MANUAL-ES.md)

Firmware version described: **0.0.6, preliminary, not released**. The first public version will be 1.0.0
([what it still needs](../CAMINO-1.0.md), in Spanish). This manual is updated with every firmware change.

The project's technical documents are in Spanish; the on-screen texts of the radio are in English.

Labels used:

- **Tested on the radio**: checked on a real RT-880G ([COMPROBACIONES](../COMPROBACIONES.md)).
- **Not tested on the radio**: works on the PC and in emulation, not yet on the air.

---

## Contents

1. [What it is and what it is not](#1-what-it-is-and-what-it-is-not)
2. [Before you start: backup](#2-before-you-start-backup)
3. [Loading the firmware](#3-loading-the-firmware)
4. [Going back to the factory firmware](#4-going-back-to-the-factory-firmware)
5. [First steps](#5-first-steps)
6. [Keys](#6-keys)
7. [Receiving](#7-receiving)
8. [Broadcast FM radio](#8-broadcast-fm-radio)
9. [APRS](#9-aprs)
10. [GPS, map and man overboard](#10-gps-map-and-man-overboard)
11. [Transmitting](#11-transmitting)
12. [Settings](#12-settings)
13. [Calibrating the crystal](#13-calibrating-the-crystal)
14. [The radio over the cable](#14-the-radio-over-the-cable)
15. [RT-880 without GPS](#15-rt-880-without-gps)
16. [Troubleshooting](#16-troubleshooting)
17. [Technical data](#17-technical-data)
18. [Licence, warranty and support](#18-licence-warranty-and-support)

---

## 1. What it is and what it is not

A free firmware that replaces Radtel's on the RT-880G, with the tactical interface of the APRS LoRa+ ecosystem: APRS with
a weak-signal decoder, messaging, station map, broadcast FM with RDS, and the same APRS rules as the DM-32
with WAVE-X+, the Android app and the trackers.

**Today (0.0.6) the radio only receives.** Transmission is locked in the firmware itself: the PTT shows `TX LOCKED` and
nothing goes out. It will be opened band by band after measuring power, deviation and harmonics ([section 11](#11-transmitting)).

The firmware **never writes** the radio's bootloader or the factory calibration. Its tests check this on every build.

> **Important.** Changing the firmware may void the warranty and the manufacturer's declaration of conformity. How you
> use the radio is governed by your licence and your country's rules. Traffic not meant for the public (airband, for
> example) may not be intercepted without authorisation, nor disclosed, in Spain and many other countries.

## 2. Before you start: backup

The radio's external flash holds the **factory calibration**, unique to each unit. If it is lost, it cannot be downloaded
from anywhere. Make the backup with the factory firmware on the radio, **before** loading anything:

```
pip install pyserial
python3 tools/rt880_copia.py puertos
python3 tools/rt880_copia.py leer PORT my-radio
```

- `PORT`: `COM3` on Windows, `/dev/ttyUSB0` on Linux. Use a **3.3 V** cable.
- Radio switched on normally, **without** the PTT, on the frequency screen. It takes about 15 minutes: do not touch it.
- It is only valid if it ends with **`COPIA VÁLIDA`** (valid backup). Keep the folder in two places. It contains personal
  data: do not publish it.

Keep the factory firmware (1.16) as well, so you can go back:

```
python3 tools/rt880_copia.py radtel RT-880_Upgrade_V1_16_250915.zip RT-880-V1.16.bin
```

Details and error messages: [COPIA](../COPIA.md).

## 3. Loading the firmware

The radio has a Radtel bootloader. To enter it: **radio off, cable connected, hold the PTT and switch it on**; release
it. From there you can load in two ways.

### With the web installer (Chrome or Edge)

1. Open the installer in Chrome or Edge: `rt880g-instalador-<version>.html` from the release, or `instalador.html` from
   the CI artifact `rt880g-instalador`.
2. **Firmware** section: choose the model (RT-880G or RT-880 without GPS) and the `.bin` file. From a release, also add
   `SHA256SUMS` and `SHA256SUMS.sig`; the page checks the image and the signature before sending anything. For your own
   build, tick «compilada por mí» (built by me).
3. Type **CARGAR**, press *Cargar el firmware* and choose the port. It takes about 85 s. Do not touch the radio or the
   cable.
4. When it finishes, switch the radio off and on normally.

*Not tested on the radio* (tested against a simulated bootloader). The first time, the command line is safer.

### From the command line

```
py tools\rt880_carga.py cargar COM3 rt880g-radio-0.0.6.bin --sumas SHA256SUMS --firma SHA256SUMS.sig
py tools\rt880_carga.py cargar COM3 rt880g-radio.bin --sin-firma        # a CI build or your own
```

*Tested on the radio.* If it stops halfway, the radio does not start but the bootloader is still there: enter it again
and repeat.

### The three images

| Image | What for |
|---|---|
| `rt880g-radio` | The radio firmware (this manual) |
| `rt880g-diag` | Diagnostics: identifies the chips and listens on FM ([DIAGNOSTICO](../DIAGNOSTICO.md)) |
| `rt880g-portadora` | Crystal calibration carrier ([section 13](#13-calibrating-the-crystal)) |

## 4. Going back to the factory firmware

Same as loading, with Radtel's image:

```
py tools\rt880_carga.py cargar COM3 RT-880-V1.16.bin
```

After going back, **switch the radio off and on**: the firmware protects the calibration inside the flash chip, and only removing power clears that.

The web installer accepts it too: it recognises factory images 1.12 to 1.16. *Tested on the radio.*

## 5. First steps

At power-on the radio goes to **Operation**: two bands, **A** (top) and **B**, each with its frequency, mode and S-meter.
The active one is the one you hear and the one ▲ ▼ move.

- **BACK** switches between A and B. **`#`** switches between VFO (free frequency) and MR (memories).
- **`*`** changes the mode: FM, AM, LSB, USB, CW, APRS…, only those valid at that frequency.
- **Step:** USB, LSB and CW keep their own, apart from the FM one: 100 Hz by default, down to 10 Hz (*Step* in RADIO, while in that mode).
- **Airband, 8.33 kHz channels:** type the channel as the chart gives it (118.010, 132.005…). Its number is not the
  frequency: the radio tunes the real one and shows it below (`ON 132.0083`), and uses the narrow filter. Those ending in
  .000, .025, .050 and .075 are 25 kHz channels. With *Step* at *8.33 kHz*, ▲ ▼ and SCAN go through every channel.
- **`ANT 2`** on the screen: that signal comes in through the second socket (broadcast FM and shortwave). Everything else, and all transmission, uses socket 1.
- **OK** opens the **F menu** (functions); **OK held**, the **settings**.
- To type a frequency: six digits (`145500` = 145.500 MHz), or with a dot: `7` `#` `1` OK = 7.1 MHz.

The version is in the F menu, *SYSTEM > ABOUT*. Over the cable, 10 s after start-up, the radio also says its version,
whether it saves to flash, and whether it has a GPS (`GPS: contesta`) or not (`GPS: no contesta`).

### Charging the battery

In the **charging base**, with the **radio switched off**: red light, charging; green, done. About 4 hours from empty. The
firmware cannot tell that the radio is in the base, so it cannot warn you. When loading *firmware* over the cable, the
battery must already be charged.

## 6. Keys

| Key | Short | Held |
|---|---|---|
| OK | select or accept; in Operation, F menu | settings (elsewhere, F menu) |
| BACK | back; in Operation, A/B | to Operation, from anywhere |
| ▲ ▼ | tune, move the list or change the value | the same, faster and faster; in Operation, **SCAN** |
| `*` `#` | left and right; in Operation, mode and VFO/MR; when typing, delete and Aa1 | `*` locks and unlocks the keypad |
| 1 to 4 | digit | the four functions below the screen |
| Middle side key | A/B | BAND |
| Lower side key | opens and closes the broadcast FM radio | THEME (colour theme) |
| Alarm | the function chosen in KEYS | **man overboard** |
| PTT | today, `TX LOCKED` | — |

- Long press: 600 ms. Keys held at power-on are ignored.
- The side keys and the alarm key are changed in *Settings > KEYS*. *Tested on the radio.*

## 7. Receiving

*Tested on the radio:* FM on VHF and UHF, squelch, S-meter, SCAN, ARS.

### Bands and receivers

- **18 to 620 MHz and 840 to 1000 MHz**: the main receiver (BK4819), on the usual antenna.
- **Below 30 MHz** (long, medium and short wave): the shortwave receiver (SI4732), on antenna 2. **Not working on the radio yet**, except broadcast FM.

| Mode | Receives | Transmits (once opened) |
|---|---|---|
| FM wide and narrow | yes | yes |
| AM | yes *(from 28 MHz up; under test)* | on 10 m |
| LSB, USB | yes *(from 28 MHz up)* | on 10 m, if it is shown to be clean |
| CW | yes *(from 28 MHz up)* | yes, in the telegraphy segments |

### Squelch and S-meter

*Settings > RADIO > Squelch*: 0 (open) to 9. It is the DM-32 / WAVE-X+ logic: it opens on the noise measured by the
receiver, learns the level of the empty channel and closes 240 ms after the signal goes. The levels were set with a
reference source (LBE-1420). With the squelch closed, the S-meter shows S0.

### VFO, memories and step

- *Settings > RADIO > Step*: tuning step, from 10 Hz. USB, LSB and CW keep their own.
- In MR, ▲ ▼ go through the memories.

### MDC-1200: who keyed up

Many professional radios send a short burst when the PTT is pressed or released, with their unit number. In **voice
FM** the radio reads it and shows `MDC 6513 PTT start` for a few seconds: the unit and the operation (*PTT start*,
*PTT end*, *Emergency*, *Radio check*, *Call alert*…; unnamed ones as `op XX/YY`). The names are those of WAVE-X+. What is received is **only shown**: no MDC-1200 command does anything on this radio.
Not tested on the radio; tested with real recordings ([MDC1200](../MDC1200.md), in Spanish).

### VOR and ILS

From 108 to 117.975 MHz in AM the radio reads the station's **Morse identification** (it takes 10 to 40 s, even with the
squelch closed). There is **no radial**: it needs audio that does not reach this radio's processor. *Under test; not for
navigation.*

### SCAN

In Operation, **▲ or ▼ held** starts scanning up or down: in VFO, step by step within the band; in MR, through the
memories. It stops when the squelch opens and resumes 2 s after the signal goes. Any key stops it. With *Squelch* at 0 it
warns and does not start.

### ARS, automatic repeater shift

In FM and VFO, when you tune to a repeater output of your IARU region, it sets the shift by itself:

| Region | 2 m | 70 cm | 6 m | 10 m |
|---|---|---|---|---|
| 1 (Europe, Africa) | −0.6 MHz (145.600–145.7875) | −7.6 MHz (438.650–439.425) | −0.6 MHz | −0.1 MHz |
| 2 (Americas) | ±0.6 MHz, as ARRL | ±5 MHz | | |
| 3 (Asia, Oceania) | as Australia | −5 MHz | | |

Only when the frequency changes: anything you set by hand is kept. Turn it off in *Settings > FM > ARS*.

### IARU region

*Settings > RADIO > Region*: **Auto**, 1, 2 or 3. Auto takes it from the GPS position (or the fixed one) and, with none,
from the time zone. The region sets the band edges, what may be transmitted and the ARS.

## 8. Broadcast FM radio

**Lower side key** (or F menu > FM). *Tested on the radio:* it plays and seeks stations.

| Key | Does |
|---|---|
| ▲ ▼ | 0.1 MHz |
| OK | seeks the next station |
| digits | the frequency: `999` or `1011` |
| `#` | saves the station (up to 10) |
| `*` | the saved stations |
| BACK | exits; the VFO goes back to where it was |

With RDS it shows the station name, programme type, radio text and the stations of the same network. *Settings > FM > FM
traffic*: tells you about traffic announcements or switches to the station giving one. The name takes a few
seconds; the other stations of the network (EON) take longer, and only if the station sends them. RDS on the radio is *under test*.

## 9. APRS

*Tested on the radio (2026-12-30):* a beacon on 144.800 MHz is decoded and shows in the station list. Weak-signal
measurements are still missing.

In APRS the speaker sounds brighter and hissier than in FM: the receiver runs without its voice filters so the decoder
hears the tones better.

### Listening to APRS

In VFO, `*` until **APRS**. In Europe, **144.800 MHz**. *Settings > APRS > Modem* chooses the modem:

| Setting | Receives |
|---|---|
| AFSK 1200 (default) | classic APRS, with the weak-signal decoder (seven slicers, more frames than Dire Wolf) |
| FSK 4800 | APRS FSK of the APRS LoRa+ trackers (Region 1: 432.500 MHz) |
| FSK 9600 | G3RUH 9600, from 400 MHz up |
| below 28 MHz | HF APRS, 300 bd on USB (receive only). **Does not work on the radio yet**: the SI4732 sideband is missing |

AX.25, FX.25 and IL2P are always received; *APRS > FEC* only says how it will transmit.

### Stations

Up to 24, newest first; an emergency always first and in red. Each with distance, bearing, speed, symbol and how it
arrived (DIRECT, via a digipeater, INET). OK opens its page; from there, GO TO.

### Messages

Written to a station, a group or a bulletin (BLN, ALL, QST, CQ…). Five tries (0, 30, 90, 210 and 510 s) until the ack.
Up to 67 characters. Today they wait in `WAITING TX`, without using up tries, because transmission is locked.

### Beacons

*APRS > Beacon*: OFF, FIXED (every N minutes), SMART (SmartBeaconing, by speed and turns) or SLOT (always at the same
second of the UTC hour). Only with a good GPS position, never an old one. Details: [BALIZAS](../BALIZAS.md).

### Alerts

- **Favourite ringer**: when a favourite station is heard.
- **Range ringer**: when any station comes within a radius you set, in km.
- **Voice Alert**: alerts on stations beaconing with your region's tone (136.5 Hz in Region 1, 100.0 Hz in Region 2):
  they are within simplex voice range.
- **Pop-up card**: a card over any screen when a station is heard for the first time since power-on, or when a message
  arrives. 5 s by default; any key dismisses it. A message also turns the screen on.

## 10. GPS, map and man overboard

- **Map** (fourth key below the screen): you in the centre and the stations to scale, 500 m to 500 km (`*` `#`). ▲ ▼
  choose a station and OK opens its page. Green line: your track.
- **Man overboard**: **hold the alarm key**. It marks the spot and opens the compass with bearing, distance and minutes
  elapsed. To end it, hold the key again and confirm. It stays active even if the radio is switched off. **It does not
  alert anyone**: it helps you get back to the spot, it is not a distress call.
- Only GPS time is used to time beacons. Without GPS, the clock is set from the **time of an FM station with RDS** (it takes two or three minutes): it shows in **amber** in the bar, and DISP > clock says `TIME SOURCE  RDS`. As soon as the GPS gives its own, GPS time rules.

## 11. Transmitting

**Today transmission is locked** throughout the firmware: `TX LOCKED`. Version 1.0.0 will transmit FM, APRS, CW and SSB
after measurements into a load, band by band. What the radio will show in each place:

| Where | What it will show |
|---|---|
| 2 m, within the region's band plan | transmits |
| 70 cm | `TX UNTESTED` until the harmonics are measured; with the factory figures it will need an external low-pass filter |
| 10 m (28.000–29.700 MHz) | CW in 28.000–28.070; FM in its segments |
| 17, 15 and 12 m | CW in 18.068–18.095, 21.000–21.070 and 24.890–24.915: `TX UNTESTED` until measured. They will need an **external low-pass filter** per band ([ESPURIAS](../normas/ESPURIAS.md)) |
| CB-27 (26.960–27.410) | `CB: RX ONLY` until conformity with EN 300 433 ([CB27](../CB27.md)) |
| 6 m and 4 m | `NO TX: RADIO`: the radio does not transmit cleanly there |
| outside the amateur bands | `RX ONLY` |
| where the band plan does not allow that mode | `NO FM HERE`, `NO CW HERE`, `NO DATA HERE` |

**Telegraphy:** the two side keys are the key (straight or iambic A/B, 10 to 30 words per minute). With *CW > Practice*
it sounds and nothing goes out. Soft 5 ms edges to avoid key clicks.

## 12. Settings

**Hold OK.** Twelve groups in alphabetical order. To search, one press per letter as on a phone (8-4-3-6 = Theme). OK saves
and BACK leaves the value as it was.

| Group | Settings |
|---|---|
| AM | AM filter (airband), SW filter (shortwave) |
| APRS | beacon, callsign, format, FEC, modem, path, symbol, alerts |
| AUDIO | AGC, Blanker, Noise reduction, Notch |
| CW | Auto space, Break-in, CW filter, CW offset, CW pitch, Keyer, Paddles, Practice, Sidetone, Speed, Weight |
| DISPLAY | Backlight, Compass, Key light, Theme, Time zone |
| EQUALIZER | Bass, Treble |
| FM | ARS, FM traffic, RPT shift, Tone, Width |
| KEYS | side keys, alarm key and the four keys below the screen |
| RADIO | Freq trim, Region, Squelch, Step |
| SSB | SSB filter |
| SYSTEM | About, Cable, Factory settings |
| WATCH | watches, MMSI, VOR |

- **Backlight**: turns the screen off after 5 s to 2 min (30 s by default). With it off, the first key only turns it on. While off, the display sleeps: less noise into the receiver and less battery drain.
- **Key light**: Off, On or With screen.
- **Settings are saved** by themselves 2 s after a change, and are still there after switching on again. Below 7.0 V of battery nothing is written: the radio says *NOT SAVING: LOW BATTERY* and saves after the next power-on with a good battery.
- *AM filter*: *Auto* (wide, and narrow on 8.33 kHz channels), *8.33 kHz* (always narrow), or *Factory* (AM the way Radtel's 1.16 does it; a test option, to compare).
- *AM filter* and *SSB filter* work from 28 MHz up (the chip has three filters: 1.7, 2.5 and 3 kHz). *SW filter*, *CW filter* and the AUDIO and EQUALIZER ones are kept but not yet heard.

Full list: [MANEJO](../MANEJO.md#ajustes) (in Spanish).

## 13. Calibrating the crystal

The radio's crystal can be off by up to ±2.5 ppm (±360 Hz at 145 MHz). It is corrected with *Settings > RADIO > Freq
trim*, in tenths of a ppm.

1. Load `rt880g-portadora`: a separate firmware that only transmits an unmodulated carrier **with the power amplifier
   off**, on 144–146 or 430–440 MHz, for 30 s at most.
2. `py tools\rt880_diag.py orden COM3 T145500000` and measure the frequency with an SDR locked to a GPSDO.
3. `py tools\rt880_diag.py ppm --nominal 145500000 --medida 145500029` gives you the *Freq trim*.
4. Load the radio firmware again and set that value.

Step by step: [CALIBRACION-CRISTAL](../CALIBRACION-CRISTAL.md) (in Spanish). *Not tested on the radio.*

## 14. The radio over the cable

With the radio firmware loaded, the radio reports over the cable what it hears:

```
py tools\traza.py COM3
am 125.000000 dBm -67 noise 17 glitch 0 snr 20 quiet 0 gain -34 af 12 sq 4 open
bc 98.000000 dBm -66 snr 29 rds 410 ok 402
```

| Word | Meaning |
|---|---|
| `fm`, `am`, `usb`, `lsb`, `cw`, `bc` | the mode; `bc`, broadcast radio |
| `dBm` | the signal, approximate: not calibrated |
| `noise` | the noise the receiver measures: 60 and up, empty channel; 25 and down, clear signal |
| `glitch`, `snr` | two more readings of the chip |
| `quiet` | the empty-channel level learned there (FM; USB, LSB and CW have their own) |
| `gain` | how far the gain has come down (AM, USB, LSB and CW) |
| `af` | the audio coming out of the receiver, RMS, in ADC counts (0 to 2047); also with the speaker muted |
| `sq`, `open` / `shut` | *Squelch* and whether it is open |
| `ident` | the VOR's letters |

Other lines come in between, when something happens:

| Line | What it says |
|---|---|
| `aprs …` | an APRS frame received |
| `mdc …` | an MDC-1200 burst: command, argument, unit and status |
| `acars …` | an ACARS message: frequency, registration, flight, label, direction (`DN` from the aircraft, `UP` from the ground) and text |
| `clock: GPS`, `clock: RDS` | where the time comes from, each time it changes |
| `stack N of M` | stack used, in bytes, every minute |
| `norx …` | the receiver is not running, and why: 1, no receiver for that frequency; 2, the chip does not tune; 3, the mode |
| `reg …` | a BK4819 register that does not read back what was written (for AM diagnosis) |

It is the same line the DM-32 with WAVE-X+ gives (*Cable = Debug log*), so `traza.py` reads both (its messages are in Spanish):

- **Both at once:** `py tools\traza.py COM3 COM5`.
- **Notes:** type something and press Enter to start a new stretch.
- **At the end** (Ctrl+C), a summary for each stretch; everything is saved in `traza-DATE-TIME.txt`.

**Measuring with a tinySA Ultra** (as generator, over USB): `tools\barrido.py` steps the level down by itself and gives the dBm correction, where the squelch opens and the sensitivity at 12 and 20 dB SINAD.

```
py tools\barrido.py COM3 --gen COM7 --perdida 30 --mhz 125 --modo am
```

`--perdida` is the loss in between, attenuators and cable, in dB. **PTT locked and a power attenuator of 30 dB or more**: a transmitting radio destroys the tinySA. Step by step (in Spanish): [PLAN-RF](../pruebas/PLAN-RF.md). *Tested only with a simulated tinySA.*

### DIAG: the radio's own readings

F menu, fourth page, `0`. The same numbers without a cable, plus battery, clock, GPS, whether settings are saved, free stack and
why it started. On FM, with a generator sending a 1 kHz tone into the antenna socket, the **SINAD**, plain and psophometric:
the sensitivity is the lowest level that gives 12 dB. *Not tested on the radio.*

![DIAG](../img/diag.png)

### Other tools

- `rt880_diag.py sinad`: measures sensitivity (SINAD) with a signal generator ([MEDIDA-SINAD](../MEDIDA-SINAD.md)).
- `rt880_diag.py plano`: with the diagnostics firmware, checks the unfiltered audio used by APRS
  ([DIAGNOSTICO](../DIAGNOSTICO.md#el-audio-plano-del-chip-aprs)).
- `rt880_diag.py informe`: with the diagnostics firmware, the chip report of your radio.

### Counting APRS stations

In APRS mode the radio writes one line per frame over the cable, two and a half seconds after hearing it:

```
py tools\aprs_oidas.py COM3
```

It says who it was, whether it came in as **AX.25**, **FX.25** or **IL2P**, whether it arrived whole (`clean`) or had to be corrected (`bits`, by changing doubtful bits; `fec`, by the FX.25 or IL2P correction), the level, the distance and whether it was heard direct. Ctrl+C gives the count by type and by station. A note and Enter start another stretch: useful to compare antennas or attenuators. Everything is kept in `oidas-DATE-TIME.txt`. The distance needs a GPS position in the radio. *Not yet tested on the radio.*

### AllStarLink: commanding a node from the keypad

**ACARS** (F menu, *NAV* page, key 9). The text messages between aircraft and the ground, in AM. The radio listens on 131.725 MHz; `*` and `#` go to 131.525, 131.825 and 131.550. At the top, the last four (`DN` from the aircraft, `UP` from the ground, registration, flight, label and age); ▲▼ pick one and its text shows below. Receive only, and you need to be near an airport or an airway. They are not meant for the public: do not disclose them. Not tried on the radio yet.

F menu, *SYSTEM* page, key `#` (**ALLSTAR**). An AllStarLink node takes DTMF commands on its own frequency; this
screen composes them, with the same rules as WAVE-X+:

![AllStarLink](../img/allstar.png)

| Command | What is sent |
|---|---|
| *Link* | `*3` and the node number |
| *Monitor* (listen only) | `*2` and the node |
| *Unlink* | `*1` and the node |
| *Status* (what is linked) | `*70` |
| *Time* | `*81` |
| *Unlink all* | `*71` |

▲▼ choose the command; the digits type the node; BACK deletes a digit; `*` and `#` step through the last nodes; OK
sends it. **It does not transmit today**: transmission is closed, and the screen only shows what would be sent
(`TX LOCKED`). The last nodes are lost at power off, until they can be sent.

### KISS TNC for APRS programs

With *Settings > System > Cable* set to **KISS TNC**, the cable works as a TNC for PinPoint APRS, APRSIS32, YAAC,
Xastir or aprx: the cable's serial port, **115200 baud, 8N1**, KISS mode. The radio, in APRS mode.

- Stations the radio hears reach the program, including those recovered with FX.25 or IL2P.
- What the program sends is **not transmitted yet**: transmission is closed, and the screen says `KISS: TX LOCKED`.
- In KISS the radio writes no text over the cable: for `traza.py` and `aprs_oidas.py`, go back to *Trace*.

Details in [KISS](../KISS.md) (Spanish). Not tested on the radio.

## 15. RT-880 without GPS

Same main board as the RT-880G, without GPS or modem on the daughterboard. The firmware should work without a position
(the radio says `GPS: no contesta`) but **it has not been tested on an RT-880**. First load the diagnostics and keep its
report. In the web installer, choose the model «RT-880 (sin GPS)».

## 16. Troubleshooting

| Problem | What to do |
|---|---|
| Loading stops with `87` or «no contesta» (no answer) | Charged battery; remove it for 10 s; reconnect the cable; restart the PC; repeat in bootloader mode |
| «Vuelve nuestra propia orden» (our own command comes back) | The radio is not in bootloader mode: switch it off and on with the PTT held |
| Black screen, **steady** green LED and dead keys | It is in loading mode (switched on with the PTT held): switch off and on again without touching it |
| Black screen and a green flash every 2 s | It is on, with the screen off to save power: press a key (*Backlight* sets the time) |
| The radio does not start after an interrupted load | Normal: the bootloader is still there. Enter it and repeat |
| Nothing is heard on a channel | Check the mode (`*`) and the Squelch; with a strong signal the S-meter must rise |
| The S-meter shows S0 on noise | Correct: with the squelch closed it shows S0 |
| The broadcast FM radio is silent | Lower side key again; turn up the volume; antenna on socket 2. If it persists, report with `traza.py` |
| `TX LOCKED` when pressing the PTT | Transmission is locked in this version |
| Settings are lost at power-off, or *NOT SAVING* shows | *LOW BATTERY*: charge it and switch on again. *NO PROTECTION*: the flash is not a Winbond or its protection does not work; the radio writes nothing ([GUARDADO](../GUARDADO.md)). *FLASH IN USE*: the area holds data that is not ours |
| On Windows the port drops | Cable straight to the PC, no hub; disable USB selective suspend ([COPIA](../COPIA.md#si-se-cae-el-puerto)) |

## 17. Technical data

| | |
|---|---|
| Processor | Artery AT32F423, at 120 MHz |
| Main receiver | BK4819: 18–620 and 840–1000 MHz |
| Shortwave and FM broadcast | SI4732: 153 kHz–30 MHz and 64–108 MHz |
| Factory transmit ranges | 18–32, 136–174 and 400–520 MHz, ≤ 10 W (locked today) |
| Factory stability | ±2.5 ppm |
| Processor clock | internal oscillator, trimmed by itself with the GPS to about ±0.15 % (±2 % without GPS) |
| Battery | RB-6D880, Li-ion, 7.4 V, 2400 mAh (17.76 Wh) |
| Display | ST7789VW, 240×320 |
| Audio for APRS | PA5 at 12 kHz by DMA |
| External flash | 4 MB (W25Q32JV-IQ in the RT-880G; P25Q32SH in some RT-880); the factory calibration is never written |

## 18. Licence, warranty and support

- Licence **GPL-3.0-or-later**. If you give the compiled firmware to someone, give them access to the source code too.
- **No warranty.** Use it at your own risk.
- Bugs and suggestions: the repository *issues*, without attaching flash backups.
- If you find it useful: [paypal.me/ea7jrs](https://paypal.me/ea7jrs).
