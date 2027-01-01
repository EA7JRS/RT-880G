/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "ajustes.h"
#include "canal_aire.h"
#include <string.h>
#include "aprs_fmt.h"
#include "funciones.h"
#include "sonido.h"

#define MARCA 0x52383830u       /* "R880" */
#define VERSION 15      /* 15: Freq trim. 14: luz de la pantalla y del teclado, ARS. 13: tarjeta emergente RX (bcn.popup). 12: Voice Alert (voice_alert, va_r3_tono10). 11: RNG ringer */

const char *const aj_grupo[N_GRUPOS] = { "AM", "APRS", "AUDIO", "CW", "DISPLAY", "EQUALIZER", "FM", "KEYS", "RADIO", "SSB", "SYSTEM", "WATCH" };
const char *const aj_grupo_que[N_GRUPOS] = { "Airband and shortwave filters", "Beacon, callsign, format", "AGC, blanker, noise, notch", "Keyer, speed, filter, pitch", "Theme, compass, clock",
	"Bass and treble", "Tone, shift, width, traffic", "Side, alarm and soft keys", "Region, squelch, step", "Filter", "About, factory settings", "DSC, 406, CH 16, SAME, MMSI" };
static const char *const si_no[] = { "Off", "On" };
static const char *const popups[] = { "Off", "3 s", "5 s", "10 s", "Hold" };    /* tarjeta emergente de RX, como el pop-up APRS de los Yaesu */
static const char *const modos[] = { "Off", "Fixed", "Smart", "Slot" };
static const char *const modems[] = { "AFSK 1200", "FSK 4800", "FSK 9600", "Off" };      /* MODEM_* */
static const char *const formatos[] = { "Plain", "Compressed", "Mic-E" };
static const char *const perfiles[] = { "Standard", "Walking", "Cycling", "Driving", "Sailing", "Custom" };
static const char *const rutas[] = { "Direct", "WIDE1-1", "WIDE2-1", "WIDE1-1,WIDE2-1" };
static const uint8_t cada[] = { 1, 2, 3, 4, 5, 6, 10, 12, 15, 20, 30, 60 };
static const struct { const char *n; char t, c; } simb[] = { { "By SSID", 0, 0 }, { "Aircraft", '/', '\'' }, { "Balloon", '/', 'O' }, { "Bicycle", '/', 'b' }, { "Car", '/', '>' },
	{ "Digipeater", '/', '#' }, { "House", '/', '-' }, { "Human", '/', '[' }, { "Motorcycle", '/', '<' }, { "Sailboat", '/', 'Y' }, { "Ship", '/', 's' }, { "Truck", '/', 'k' }, { "Van", '/', 'v' } };
static const char *const temas[] = { "Dark", "Light", "Night" };
static const char *const rumbos[] = { "North up", "Heading up" };
static const char *const anchos[] = { "Wide", "Narrow" };
static const char *const reduce[] = { "Off", "NR", "NR2" };
static const char *const am_aire[] = { "Auto", "8.33 kHz", "Factory" };          /* Auto: ancho, y estrecho en los canales de 8,33 kHz (canal_aire.h). Factory: la receta de la 1.16, para comparar (lineal.c) */
static const char *const am_oc[] = { "1 kHz", "1.8 kHz", "2 kHz", "2.5 kHz", "3 kHz", "4 kHz", "6 kHz" };
static const char *const cw_ancho[] = { "50 Hz", "100 Hz", "150 Hz", "250 Hz", "350 Hz", "500 Hz" };           /* sonido.c: cw_a */
static const char *const manips[] = { "Straight", "Iambic A", "Iambic B" };        /* CWK_* */
static const char *const palas[] = { "Normal", "Reversed" };
static const char *const pesos[] = { "2.5", "2.8", "3.0", "3.2", "3.5", "4.0", "4.5" };       /* cw_peso10 */
static const char *const pausas[] = { "0.5 s", "0.8 s", "1.0 s", "1.5 s", "2.0 s" };           /* cw_pausa_ms */
static const char *const niveles[] = { "Off", "Low", "Mid", "High" };
static const char *const fecs[] = { "AX.25", "FX.25 16", "FX.25 32", "FX.25 64", "IL2P+CRC" };      /* FEC_*: los nombres de WAVE-X+ y el orden del tracker */
static const char *const traficos[] = { "Off", "Alert", "Switch" };
static const uint16_t luces_s[] = { 0, 5, 10, 20, 30, 60, 120 };       /* luz de la pantalla; 0 siempre */
static const char *const luces[] = { "Always on", "5 s", "10 s", "20 s", "30 s", "1 min", "2 min" };
static const char *const cables[] = { "Trace", "KISS TNC" };
static const char *const luces_tec[] = { "Off", "On", "With screen" };       /* los de «FM traffic» de WAVE-X+ */
static const char *const regiones[] = { "Auto", "1", "2", "3" };
static const char *const ssb[] = { "0.5 kHz", "1 kHz", "1.2 kHz", "2.2 kHz", "3 kHz", "4 kHz" };
static const struct { const char *n; int32_t hz; } despl[] = { { "Simplex", 0 }, { "-0.1 MHz", -100000 }, { "-0.6 MHz", -600000 }, { "+0.6 MHz", 600000 }, { "-1.6 MHz", -1600000 }, { "+1.6 MHz", 1600000 },
	{ "-5 MHz", -5000000 }, { "+5 MHz", 5000000 }, { "-7.6 MHz", -7600000 }, { "+7.6 MHz", 7600000 } };
static const struct { const char *n; uint32_t hz; } pasos[] = { { "10 Hz", 10 }, { "100 Hz", 100 }, { "1 kHz", 1000 }, { "5 kHz", 5000 }, { "6.25 kHz", 6250 }, { "8.33 kHz", PASO_833 }, { "9 kHz", 9000 }, { "10 kHz", 10000 }, { "12.5 kHz", 12500 },
	{ "25 kHz", 25000 }, { "50 kHz", 50000 }, { "100 kHz", 100000 } };
static const uint16_t tonos[] = { 0, 670, 693, 719, 744, 770, 797, 825, 854, 885, 915, 948, 974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273, 1318, 1365, 1413, 1462, 1514, 1567, 1598,
	1622, 1655, 1679, 1713, 1738, 1773, 1799, 1835, 1862, 1899, 1928, 1966, 1995, 2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541 };
#define N(x) ((int16_t)(sizeof (x) / sizeof (x)[0] - 1))

const ajuste_t ajuste[] = {
	{ "AM filter", "Auto: narrow on 8.33 kHz channels only", GR_AM, AJ_LISTA, AJ_AM_AIRE, 0, N(am_aire) },
	{ "SW filter", "Shortwave AM: channel width", GR_AM, AJ_LISTA, AJ_AM_OC, 0, N(am_oc) },
	{ "Altitude", "Adds the GPS altitude", GR_APRS, AJ_LISTA, AJ_ALTITUD, 0, 1 },
	{ "Ambiguity", "Digits of the position left out", GR_APRS, AJ_NUMERO, AJ_AMBIG, 0, 4 },
	{ "Beacon comment", "Sent with the position", GR_APRS, AJ_TEXTO, AJ_COMENTARIO, 0, 43 },
	{ "Beacon interval", "Fixed and Slot modes", GR_APRS, AJ_LISTA, AJ_CADA, 0, N(cada) },
	{ "Beacon TX", "When the position is sent", GR_APRS, AJ_LISTA, AJ_BCN_MODO, 0, N(modos) },
	{ "Callsign", "Nothing is sent without it", GR_APRS, AJ_TEXTO, AJ_INDICATIVO, 0, 6 },
	{ "DAO precision", "DAO: position to about 2 m", GR_APRS, AJ_LISTA, AJ_DAO, 0, 1 },
	{ "Digi path", "Digipeaters asked to repeat it", GR_APRS, AJ_LISTA, AJ_RUTA, 0, N(rutas) },
	{ "Favourite ringer", "Alert when a pinned station is heard", GR_APRS, AJ_LISTA, AJ_FAVRING, 0, 1 },
	{ "FEC", "Error correction sent. All are received", GR_APRS, AJ_LISTA, AJ_FEC, 0, N(fecs) },
	{ "Format", "Mic-E is the shortest", GR_APRS, AJ_LISTA, AJ_FORMATO, 0, N(formatos) },
	{ "Modem", "FSK 9600: UHF only. HF is 300 bd", GR_APRS, AJ_LISTA, AJ_MODEM, 0, N(modems) },
	{ "My symbol", "What others see on the map", GR_APRS, AJ_LISTA, AJ_SIMBOLO, 0, N(simb) },
	{ "Pop-up card", "RX card over any screen, by class", GR_APRS, AJ_LISTA, AJ_POPUP, 0, N(popups) },
	{ "Range ringer", "Alert when a station comes within (km); 0 off", GR_APRS, AJ_NUMERO, AJ_RNG, 0, 100 },
	{ "SB fast rate", "Custom: beacon every (s) when fast", GR_APRS, AJ_NUMERO, AJ_SBC_FAST, 10, 180 },
	{ "SB high speed", "Custom: above it, fast rate (km/h)", GR_APRS, AJ_NUMERO, AJ_SBC_HIGH, 6, 90 },
	{ "SB low speed", "Custom: below it, slow rate (km/h)", GR_APRS, AJ_NUMERO, AJ_SBC_LOW, 2, 30 },
	{ "SB slow rate", "Custom: beacon every (min) when slow", GR_APRS, AJ_NUMERO, AJ_SBC_SLOW, 1, 100 },
	{ "SB turn angle", "Custom: smallest turn that beacons (deg)", GR_APRS, AJ_NUMERO, AJ_SBC_TURN, 5, 90 },
	{ "SB turn slope", "Custom: turn sensitivity vs speed", GR_APRS, AJ_NUMERO, AJ_SBC_SLOPE, 1, 255 },
	{ "SB turn time", "Custom: shortest gap after a turn (s)", GR_APRS, AJ_NUMERO, AJ_SBC_TIME, 5, 180 },
	{ "Slot", "Second of the interval, UTC", GR_APRS, AJ_NUMERO, AJ_TURNO, -1, 359 },
	{ "SmartBeaconing", "Profile for the Smart mode", GR_APRS, AJ_LISTA, AJ_PERFIL, 0, N(perfiles) },
	{ "SSID", "7 handheld, 9 car, 8 boat", GR_APRS, AJ_NUMERO, AJ_SSID, 0, 15 },
	{ "Timestamp", "UTC time from the GPS", GR_APRS, AJ_LISTA, AJ_HORA, 0, 1 },
	{ "Voice Alert", "Beacon subtone by region; rings tone stations", GR_APRS, AJ_LISTA, AJ_VOICEALERT, 0, 1 },
	{ "Voice Alert tone", "Region 3: custom subtone (R1/R2 are fixed)", GR_APRS, AJ_LISTA, AJ_VA_R3, 1, N(tonos) },
	{ "AGC", "Evens the level in AM, SSB and CW", GR_AUDIO, AJ_LISTA, AJ_AGC, 0, 1 },
	{ "Blanker", "Takes out clicks: ignition, fences", GR_AUDIO, AJ_LISTA, AJ_BLANKER, 0, 1 },
	{ "Noise reduction", "NR2 is stronger and slower", GR_AUDIO, AJ_LISTA, AJ_NR, 0, N(reduce) },
	{ "Notch", "Takes out a steady whistle", GR_AUDIO, AJ_LISTA, AJ_NOTCH, 0, 1 },
	{ "Auto space", "Holds a letter until the gap is right", GR_CW, AJ_LISTA, AJ_CW_ACS, 0, 1 },
	{ "Break-in", "Back to receive this long after the key", GR_CW, AJ_LISTA, AJ_CW_PAUSA, 0, N(pausas) },
	{ "CW filter", "Width around the note", GR_CW, AJ_LISTA, AJ_CW_ANCHO, 0, N(cw_ancho) },
	{ "CW offset", "Moves the received note onto the pitch", GR_CW, AJ_NUMERO, AJ_CW_DESP, -6, 6 },
	{ "CW pitch", "Note of a signal tuned dead on", GR_CW, AJ_LISTA, AJ_CW_TONO, 0, 14 },
	{ "Keyer", "Side 1 and 2 are the key in CW", GR_CW, AJ_LISTA, AJ_CW_MANIP, 0, N(manips) },
	{ "Paddles", "Normal: side 1 dots, side 2 dashes", GR_CW, AJ_LISTA, AJ_CW_PALAS, 0, 1 },
	{ "Practice", "The key sounds, nothing is sent", GR_CW, AJ_LISTA, AJ_CW_PRACT, 0, 1 },
	{ "Sidetone", "The key heard in the speaker", GR_CW, AJ_LISTA, AJ_CW_LOCAL, 0, N(niveles) },
	{ "Speed", "Words per minute, iambic keyer", GR_CW, AJ_NUMERO, AJ_CW_WPM, CW_WPM_MIN, CW_WPM_MAX },
	{ "Weight", "Dash to dot ratio. 3.0 is standard", GR_CW, AJ_LISTA, AJ_CW_PESO, 0, N(pesos) },
	{ "Backlight", "Screen light after the last key", GR_PANTALLA, AJ_LISTA, AJ_LUZ, 0, N(luces) },
	{ "Compass", "What is at the top", GR_PANTALLA, AJ_LISTA, AJ_RUMBO, 0, 1 },
	{ "Key light", "Keypad light", GR_PANTALLA, AJ_LISTA, AJ_LUZ_TECLAS, 0, N(luces_tec) },
	{ "Theme", "Night: red, keeps night vision", GR_PANTALLA, AJ_LISTA, AJ_TEMA, 0, N(temas) },
	{ "Time zone", "Hours from UTC", GR_PANTALLA, AJ_NUMERO, AJ_HUSO, -12, 14 },
	{ "Bass", "Below 250 Hz, in steps of 3 dB", GR_ECUAL, AJ_NUMERO, AJ_GRAVES, -4, 4 },
	{ "Treble", "Above 2 kHz, in steps of 3 dB", GR_ECUAL, AJ_NUMERO, AJ_AGUDOS, -4, 4 },
	{ "ARS", "Auto repeater shift, by IARU region", GR_FM, AJ_LISTA, AJ_ARS, 0, 1 },
	{ "FM traffic", "Broadcast RDS traffic news: note or go to it", GR_FM, AJ_LISTA, AJ_FM_TRAF, 0, N(traficos) },
	{ "RPT shift", "Transmit shift for repeaters", GR_FM, AJ_LISTA, AJ_DESPL, 0, N(despl) },
	{ "Tone", "CTCSS sent and received", GR_FM, AJ_LISTA, AJ_TONO, 0, N(tonos) },
	{ "Width", "Wide 25 kHz, narrow 12.5 kHz", GR_FM, AJ_LISTA, AJ_ANCHO, 0, 1 },
	{ "Alarm key", "Short press", GR_TECLAS, AJ_LISTA, AJ_ALARMA, 0, N_FN - 1 },
	{ "Alarm key, hold", "Long press", GR_TECLAS, AJ_LISTA, AJ_ALARMA_L, 0, N_FN - 1 },
	{ "Side 1", "Short press", GR_TECLAS, AJ_LISTA, AJ_LAT1, 0, N_FN - 1 },
	{ "Side 1, hold", "Long press", GR_TECLAS, AJ_LISTA, AJ_LAT1_L, 0, N_FN - 1 },
	{ "Side 2", "Short press", GR_TECLAS, AJ_LISTA, AJ_LAT2, 0, N_FN - 1 },
	{ "Side 2, hold", "Long press", GR_TECLAS, AJ_LISTA, AJ_LAT2_L, 0, N_FN - 1 },
	{ "Soft key 1", "Hold 1", GR_TECLAS, AJ_LISTA, AJ_P1, 0, N_FN - 1 },
	{ "Soft key 2", "Hold 2", GR_TECLAS, AJ_LISTA, AJ_P2, 0, N_FN - 1 },
	{ "Soft key 3", "Hold 3", GR_TECLAS, AJ_LISTA, AJ_P3, 0, N_FN - 1 },
	{ "Soft key 4", "Hold 4", GR_TECLAS, AJ_LISTA, AJ_P4, 0, N_FN - 1 },
	{ "Freq trim", "Crystal correction (ppm), from the carrier test", GR_RADIO, AJ_NUMERO, AJ_TRIM, -50, 50 },
	{ "Region", "IARU band plan. Auto: by position", GR_RADIO, AJ_LISTA, AJ_REGION, 0, N(regiones) },
	{ "Squelch", "0 is open. Higher: stronger signals only", GR_RADIO, AJ_NUMERO, AJ_SQL, 0, 9 },
	{ "Step", "SSB and CW keep their own", GR_RADIO, AJ_LISTA, AJ_PASO, 0, N(pasos) },
	{ "SSB filter", "Audio width in LSB and USB", GR_SSB, AJ_LISTA, AJ_SSB, 0, N(ssb) },
	{ "About", "Version, licence and credits", GR_SISTEMA, AJ_ACCION, AJ_ACERCA, 0, 0 },
	{ "Cable", "Trace: test tools. KISS TNC: APRS programs", GR_SISTEMA, AJ_LISTA, AJ_CABLE, 0, N(cables) },
	{ "Factory settings", "Erases every setting", GR_SISTEMA, AJ_ACCION, AJ_FABRICA, 0, 0 },
	{ "Auto channel", "Follow the channel a DSC call names", GR_GUARDIA, AJ_LISTA, AJ_AUTOCANAL, 0, 1 },
	{ "MMSI 1", "DSC calls to it alert you", GR_GUARDIA, AJ_TEXTO, AJ_MMSI1, 0, 9 },
	{ "MMSI 2", "DSC calls to it alert you", GR_GUARDIA, AJ_TEXTO, AJ_MMSI2, 0, 9 },
	{ "SAME county", "6 digits. Empty: every county", GR_GUARDIA, AJ_TEXTO, AJ_CONDADO, 0, 6 },
	{ "VOR offset", "This radio's own error, 0.1 degree", GR_GUARDIA, AJ_NUMERO, AJ_VOR, -1800, 1800 },
	{ "Watch 406", "Distress beacons, 406 MHz", GR_GUARDIA, AJ_LISTA, AJ_G406, 0, 1 },
	{ "Watch CH 16", "Marine distress and calling, voice", GR_GUARDIA, AJ_LISTA, AJ_G16, 0, 1 },
	{ "Watch DSC", "Marine channel 70, digital calls", GR_GUARDIA, AJ_LISTA, AJ_GDSC, 0, 1 },
	{ "Watch SAME", "Weather alerts, USA and Canada", GR_GUARDIA, AJ_LISTA, AJ_GSAME, 0, 1 },
};
const int n_ajustes = sizeof ajuste / sizeof ajuste[0];

/* ---- guardar ---- */
static uint32_t suma(const ajustes_t *a)
{
	uint32_t h = 2166136261u;
	const uint8_t *p = (const uint8_t *)a;
	for (unsigned i = 0; i < sizeof *a - sizeof a->suma; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}
void ajustes_fabrica(ajustes_t *a)
{
	memset(a, 0, sizeof *a);
	a->marca = MARCA; a->version = VERSION; a->largo = (uint16_t)sizeof *a;
	a->bcn.ssid = 7; a->bcn.modo = BCN_OFF; a->bcn.cada_s = 600; a->bcn.turno_s = TURNO_AUTO; a->bcn.hora = 1; a->bcn.altitud = 1;
	a->bcn.popup = 2;              /* tarjeta emergente, 5 s: apagada de fábrica nadie la encontraba (Manuel, 2026-12-30) */
	strcpy(a->bcn.ruta, "WIDE1-1,WIDE2-1"); strcpy(a->bcn.comentario, "RT-880G");
	memcpy(a->bcn.sbc, baliza_sbc_def, 7);          /* SmartBeaconing Custom: valores de serie del FT5DE */
	static const uint8_t p[4] = { FN_BCN, FN_MSG, FN_SLIST, FN_MAP };
	memcpy(a->programa, p, 4);
	a->lateral[0][0] = FN_AB; a->lateral[0][1] = FN_BAND; a->lateral[1][0] = FN_FM; a->lateral[1][1] = FN_THEME;
	a->alarma[0] = FN_NADA; a->alarma[1] = FN_MOB;
	a->cw.wpm = 20; a->cw.peso = 2; a->cw.pausa = 1; a->cw.local = 2;      /* vertical, 20 ppm, 3,0, 0,8 s, tono medio */
	a->luz = 4; a->luz_teclas = 2;  /* 30 s; el teclado se enciende con la pantalla */
	a->ars = 1;
	a->fm_trafico = 1;              /* Alert, como WAVE-X+ */
	a->son.am_oc = 2; a->son.cw_ancho = 3; a->son.cw_tono = 8; a->son.ssb = 4; a->son.sql = 4;       /* 2 kHz, 250 Hz, 700 Hz, 3 kHz */
	ajustes_sella(a);
}
void ajustes_sella(ajustes_t *a) { a->suma = suma(a); }
int ajustes_buenos(const ajustes_t *a)
{
	if (a->marca != MARCA || a->version != VERSION || a->largo != sizeof *a || a->suma != suma(a)) return 0;
	return memchr(a->bcn.indicativo, 0, sizeof a->bcn.indicativo) && memchr(a->bcn.ruta, 0, sizeof a->bcn.ruta) && memchr(a->bcn.comentario, 0, sizeof a->bcn.comentario)
	    && memchr(a->mmsi[0], 0, 10) && memchr(a->mmsi[1], 0, 10) && memchr(a->condado, 0, sizeof a->condado);
}

/* ---- leer y cambiar ---- */
static uint8_t *tecla(ajustes_t *a, int id)
{
	if (id >= AJ_P1) return &a->programa[id - AJ_P1];
	if (id >= AJ_LAT1) return &a->lateral[(id - AJ_LAT1) / 2][(id - AJ_LAT1) & 1];
	return &a->alarma[id - AJ_ALARMA];
}
int aj_lee(const ajustes_t *a, const canal_t *c, int id)
{
	const bcn_cfg_t *b = &a->bcn;
	int i = 0;
	switch (id) {
	case AJ_ALTITUD: return b->altitud;
	case AJ_FAVRING: return b->fav_ring;
	case AJ_VOICEALERT: return b->voice_alert;
	case AJ_POPUP: return b->popup;
	case AJ_VA_R3: { const uint16_t t = b->va_r3_tono10 ? b->va_r3_tono10 : 1365; i = 1; while (i < N(tonos) && tonos[i] < t) i++; return i; }
	case AJ_RNG: return b->rng_km;
	case AJ_AMBIG: return b->amb;
	case AJ_BCN_MODO: return b->modo;
	case AJ_DAO: return b->dao;
	case AJ_FORMATO: return b->formato;
	case AJ_CADA: while (i < N(cada) && cada[i] * 60 < b->cada_s) i++; return i;
	case AJ_RUTA: while (i < N(rutas) && strcmp(b->ruta, i ? rutas[i] : "")) i++; return i;
	case AJ_TURNO: return b->turno_s == TURNO_AUTO ? -1 : b->turno_s / 10;
	case AJ_PERFIL: return b->perfil;
	case AJ_SBC_LOW: return b->sbc[0];
	case AJ_SBC_HIGH: return b->sbc[1];
	case AJ_SBC_SLOW: return b->sbc[2];
	case AJ_SBC_FAST: return b->sbc[3];
	case AJ_SBC_TURN: return b->sbc[4];
	case AJ_SBC_SLOPE: return b->sbc[5];
	case AJ_SBC_TIME: return b->sbc[6];
	case AJ_SSID: return b->ssid;
	case AJ_SIMBOLO: while (i < N(simb) && (simb[i].t != b->sim_t || simb[i].c != b->sim_c)) i++; return i;
	case AJ_HORA: return b->hora;
	case AJ_ANCHO: return c->estrecho;
	case AJ_DESPL: while (i < N(despl) && despl[i].hz != c->desplaza) i++; return i;
	case AJ_PASO: while (i < N(pasos) && pasos[i].hz < vfo_paso(c)) i++; return i;
	case AJ_TONO: while (i < N(tonos) && tonos[i] < c->tono) i++; return i;
	case AJ_RUMBO: return a->rumbo_arriba;
	case AJ_TEMA: return a->tema;
	case AJ_HUSO: return a->huso;
	case AJ_AUTOCANAL: return a->canal_auto;
	case AJ_MODEM: return a->modem;
	case AJ_REGION: return a->region;
	case AJ_FEC: return a->fec;
	case AJ_FM_TRAF: return a->fm_trafico;
	case AJ_LUZ: return a->luz;
	case AJ_ARS: return a->ars;
	case AJ_TRIM: return a->trim;
	case AJ_LUZ_TECLAS: return a->luz_teclas;
	case AJ_CABLE: return a->cable;
	case AJ_VOR: return a->vor_aj;
	case AJ_GRAVES: return a->son.graves;
	case AJ_AGUDOS: return a->son.agudos;
	case AJ_CW_DESP: return a->son.cw_desp;
	case AJ_G16: case AJ_GDSC: case AJ_G406: case AJ_GSAME: return a->guardia >> (id - AJ_G16) & 1;
	default: if (id >= AJ_AGC && id <= AJ_SQL) return (&a->son.agc)[id - AJ_AGC];
		if (id >= AJ_CW_MANIP && id <= AJ_CW_PRACT) return (&a->cw.manip)[id - AJ_CW_MANIP];
		return id >= AJ_ALARMA && id <= AJ_P4 ? *tecla((ajustes_t *)(uintptr_t)a, id) : 0;
	}
}
void aj_pon(ajustes_t *a, canal_t *c, int id, int v)
{
	bcn_cfg_t *b = &a->bcn;
	const ajuste_t *j = 0;
	for (int i = 0; i < n_ajustes; i++) if (ajuste[i].id == id) j = &ajuste[i];
	if (!j || v < j->min || v > j->max) return;
	switch (id) {
	case AJ_ALTITUD: b->altitud = (uint8_t)v; break;
	case AJ_FAVRING: b->fav_ring = (uint8_t)v; break;
	case AJ_VOICEALERT: b->voice_alert = (uint8_t)v; break;
	case AJ_POPUP: b->popup = (uint8_t)v; break;
	case AJ_VA_R3: b->va_r3_tono10 = tonos[v]; break;
	case AJ_RNG: b->rng_km = (uint8_t)v; break;
	case AJ_AMBIG: b->amb = (uint8_t)v; break;
	case AJ_BCN_MODO: b->modo = (uint8_t)v; break;
	case AJ_DAO: b->dao = (uint8_t)v; break;
	case AJ_FORMATO: b->formato = (uint8_t)v; break;
	case AJ_CADA: b->cada_s = (uint16_t)(cada[v] * 60); break;
	case AJ_RUTA: strcpy(b->ruta, v ? rutas[v] : ""); break;
	case AJ_TURNO: b->turno_s = v < 0 ? TURNO_AUTO : (uint16_t)(v * 10); break;
	case AJ_PERFIL: b->perfil = (uint8_t)v; break;
	case AJ_SBC_LOW: b->sbc[0] = (uint8_t)v; break;
	case AJ_SBC_HIGH: b->sbc[1] = (uint8_t)v; break;
	case AJ_SBC_SLOW: b->sbc[2] = (uint8_t)v; break;
	case AJ_SBC_FAST: b->sbc[3] = (uint8_t)v; break;
	case AJ_SBC_TURN: b->sbc[4] = (uint8_t)v; break;
	case AJ_SBC_SLOPE: b->sbc[5] = (uint8_t)v; break;
	case AJ_SBC_TIME: b->sbc[6] = (uint8_t)v; break;
	case AJ_SSID: b->ssid = (uint8_t)v; break;
	case AJ_SIMBOLO: b->sim_t = simb[v].t; b->sim_c = simb[v].c; break;
	case AJ_HORA: b->hora = (uint8_t)v; break;
	case AJ_ANCHO: c->estrecho = (uint8_t)v; break;
	case AJ_DESPL: c->desplaza = despl[v].hz; break;
	case AJ_PASO: vfo_paso_poner(c, pasos[v].hz); break;
	case AJ_TONO: c->tono = tonos[v]; break;
	case AJ_RUMBO: a->rumbo_arriba = (uint8_t)v; break;
	case AJ_TEMA: a->tema = (uint8_t)v; break;
	case AJ_HUSO: a->huso = (int8_t)v; break;
	case AJ_AUTOCANAL: a->canal_auto = (uint8_t)v; break;
	case AJ_MODEM: a->modem = (uint8_t)v; break;
	case AJ_REGION: a->region = (uint8_t)v; break;
	case AJ_FEC: a->fec = (uint8_t)v; break;
	case AJ_FM_TRAF: a->fm_trafico = (uint8_t)v; break;
	case AJ_LUZ: a->luz = (uint8_t)v; break;
	case AJ_ARS: a->ars = (uint8_t)(v != 0); break;
	case AJ_TRIM: a->trim = (int8_t)(v < -50 ? -50 : v > 50 ? 50 : v); break;
	case AJ_LUZ_TECLAS: a->luz_teclas = (uint8_t)v; break;
	case AJ_CABLE: a->cable = (uint8_t)v; break;
	case AJ_VOR: a->vor_aj = (int16_t)v; break;
	case AJ_GRAVES: a->son.graves = (int8_t)v; break;
	case AJ_AGUDOS: a->son.agudos = (int8_t)v; break;
	case AJ_CW_DESP: a->son.cw_desp = (int8_t)v; break;
	case AJ_G16: case AJ_GDSC: case AJ_G406: case AJ_GSAME: { const int k = 1 << (id - AJ_G16); a->guardia = (uint8_t)(v ? a->guardia | k : a->guardia & ~k); break; }
	default:
		if (id >= AJ_CW_MANIP && id <= AJ_CW_PRACT) (&a->cw.manip)[id - AJ_CW_MANIP] = (uint8_t)v;
		else if (id >= AJ_AGC && id <= AJ_SQL) (&a->son.agc)[id - AJ_AGC] = (uint8_t)v;
		else if (id >= AJ_ALARMA && id <= AJ_P4) *tecla(a, id) = (uint8_t)v;
		break;
	}
}
char *aj_texto(ajustes_t *a, int id, int *max)
{
	if (id == AJ_INDICATIVO) { *max = (int)sizeof a->bcn.indicativo - 1; return a->bcn.indicativo; }
	if (id == AJ_COMENTARIO) { *max = (int)sizeof a->bcn.comentario - 1; return a->bcn.comentario; }
	if (id == AJ_MMSI1 || id == AJ_MMSI2) { *max = 9; return a->mmsi[id - AJ_MMSI1]; }
	if (id == AJ_CONDADO) { *max = 6; return a->condado; }
	return 0;
}
static void pon(char *o, int max, const char *s) { int i = 0; for (; s[i] && i < max - 1; i++) o[i] = s[i]; o[i] = 0; }
static void cifra(char *o, int max, int v, const char *u, int signo)
{
	char b[16]; int n = 0, k = 0;
	unsigned x = (unsigned)(v < 0 ? -v : v);
	char t[6];
	if (v < 0) b[n++] = '-'; else if (signo) b[n++] = '+';
	do t[k++] = (char)('0' + x % 10); while ((x /= 10) && k < 6);
	while (k) b[n++] = t[--k];
	while (*u && n < 15) b[n++] = *u++;
	b[n] = 0;
	pon(o, max, b);
}
void aj_valor(const ajustes_t *a, const canal_t *c, const ajuste_t *j, char *o, int max)
{
	const int v = aj_lee(a, c, j->id);
	int m;
	o[0] = 0;
	switch (j->id) {
	case AJ_NR: pon(o, max, reduce[v % 3]); break;
	case AJ_AM_AIRE: pon(o, max, am_aire[v % (N(am_aire) + 1)]); break;
	case AJ_AM_OC: pon(o, max, am_oc[v % (N(am_oc) + 1)]); break;
	case AJ_CW_ANCHO: pon(o, max, cw_ancho[v % (N(cw_ancho) + 1)]); break;
	case AJ_CW_TONO: cifra(o, max, sonido_nota_hz(v), " Hz", 0); break;
	case AJ_CW_DESP: if (v) cifra(o, max, v * 50, " Hz", 1); else pon(o, max, "0 Hz"); break;
	case AJ_SSB: pon(o, max, ssb[v % (N(ssb) + 1)]); break;
	case AJ_SQL: if (v) cifra(o, max, v, "", 0); else pon(o, max, "Open"); break;
	case AJ_TRIM: {                         /* décimas: −0.2 ppm */
		char b[12]; int n = 0; unsigned x = (unsigned)(v < 0 ? -v : v);
		b[n++] = v < 0 ? '-' : v > 0 ? '+' : ' ';
		if (x >= 10) b[n++] = (char)('0' + x / 10); else b[n++] = '0';
		b[n++] = '.'; b[n++] = (char)('0' + x % 10); b[n] = 0;
		char t[20]; int k = 0; for (int i = (v == 0); b[i]; i++) t[k++] = b[i];
		const char *u = " ppm"; while (*u) t[k++] = *u++; t[k] = 0;
		pon(o, max, t); break;
	}
	case AJ_FEC: pon(o, max, fecs[v >= 0 && v <= N(fecs) ? v : 0]); break;
	case AJ_FM_TRAF: pon(o, max, traficos[v >= 0 && v <= N(traficos) ? v : 0]); break;
	case AJ_LUZ: pon(o, max, luces[v >= 0 && v <= N(luces) ? v : 0]); break;
	case AJ_CABLE: pon(o, max, cables[v == 1]); break;
	case AJ_LUZ_TECLAS: pon(o, max, luces_tec[v >= 0 && v <= N(luces_tec) ? v : 0]); break;
	case AJ_CW_MANIP: pon(o, max, manips[v % 3]); break;
	case AJ_CW_PALAS: pon(o, max, palas[v & 1]); break;
	case AJ_CW_PESO: pon(o, max, pesos[v % (N(pesos) + 1)]); break;
	case AJ_CW_PAUSA: pon(o, max, pausas[v % (N(pausas) + 1)]); break;
	case AJ_CW_LOCAL: pon(o, max, niveles[v & 3]); break;
	case AJ_CW_WPM: cifra(o, max, v, " WPM", 0); break;
	case AJ_REGION: if (v) pon(o, max, regiones[v & 3]); else { char u[8] = "Auto: 1"; u[6] = (char)('0' + bandas_region_ahora()); pon(o, max, u); } break;
	case AJ_MODEM: pon(o, max, modems[v >= 0 && v <= N(modems) ? v : 0]); break;
	case AJ_GRAVES: case AJ_AGUDOS: if (v) cifra(o, max, v * 3, " dB", 1); else pon(o, max, "Flat"); break;
	case AJ_ARS:
	case AJ_AGC: case AJ_BLANKER: case AJ_NOTCH:
	case AJ_CW_ACS: case AJ_CW_PRACT:
	case AJ_ALTITUD: case AJ_FAVRING: case AJ_VOICEALERT: case AJ_DAO: case AJ_HORA: case AJ_AUTOCANAL: case AJ_G16: case AJ_GDSC: case AJ_G406: case AJ_GSAME: pon(o, max, si_no[v & 1]); break;
	case AJ_BCN_MODO: pon(o, max, modos[v & 3]); break;
	case AJ_FORMATO: pon(o, max, formatos[v % 3]); break;
	case AJ_CADA: cifra(o, max, cada[v], " min", 0); break;
	case AJ_RUTA: pon(o, max, rutas[v]); break;
	case AJ_TURNO: if (v < 0) pon(o, max, "Auto"); else cifra(o, max, v * 10, " s", 0); break;
	case AJ_PERFIL: pon(o, max, perfiles[v % N(perfiles)]); break;
	case AJ_SBC_LOW: case AJ_SBC_HIGH: cifra(o, max, v, " km/h", 0); break;
	case AJ_SBC_SLOW: cifra(o, max, v, " min", 0); break;
	case AJ_SBC_FAST: case AJ_SBC_TIME: cifra(o, max, v, " s", 0); break;
	case AJ_SBC_TURN: cifra(o, max, v, " deg", 0); break;
	case AJ_SBC_SLOPE: cifra(o, max, v, "", 0); break;
	case AJ_SIMBOLO: pon(o, max, simb[v].n); break;
	case AJ_ANCHO: pon(o, max, anchos[v & 1]); break;
	case AJ_DESPL: pon(o, max, despl[v].n); break;
	case AJ_PASO: pon(o, max, pasos[v].n); break;
	case AJ_TONO: if (!v) pon(o, max, "Off"); else { char u[8] = { '.', (char)('0' + tonos[v] % 10), ' ', 'H', 'z', 0 }; cifra(o, max, tonos[v] / 10, u, 0); } break;
	case AJ_RUMBO: pon(o, max, rumbos[v & 1]); break;
	case AJ_TEMA: pon(o, max, temas[v % 3]); break;
	case AJ_HUSO: cifra(o, max, v, " h", 1); break;
	case AJ_VOR: { char u[8] = { '.', (char)('0' + (v < 0 ? -v : v) % 10), '\xB0', 0 }; if (v < 0 && v > -10) { o[0] = '-'; cifra(o + 1, max - 1, 0, u, 0); } else cifra(o, max, v / 10, u, 1); break; }
	case AJ_INDICATIVO: case AJ_COMENTARIO: case AJ_MMSI1: case AJ_MMSI2: case AJ_CONDADO: { const char *s = aj_texto((ajustes_t *)(uintptr_t)a, j->id, &m); pon(o, max, s[0] ? s : "Not set"); break; }
	case AJ_RNG: if (!v) pon(o, max, "Off"); else cifra(o, max, v, " km", 0); break;
	case AJ_POPUP: pon(o, max, popups[v % N(popups)]); break;
	case AJ_VA_R3: { char u[8] = { '.', (char)('0' + tonos[v] % 10), ' ', 'H', 'z', 0 }; cifra(o, max, tonos[v] / 10, u, 0); } break;
	case AJ_AMBIG: case AJ_SSID: cifra(o, max, v, "", 0); break;
	default: if (j->id >= AJ_ALARMA && j->id <= AJ_P4) pon(o, max, fn_nombre[v < N_FN ? v : 0]); break;
	}
}
int aj_del_canal(int id) { return id >= AJ_ANCHO && id <= AJ_TONO; }
int aj_en_grupo(int g, uint8_t *ix, int max)
{
	int n = 0;
	for (int i = 0; i < n_ajustes && n < max; i++) if (ajuste[i].grupo == g) ix[n++] = (uint8_t)i;
	return n;
}
static char cifra_de(char c)
{
	static const char t[] = "22233344455566677778889999";
	if (c >= 'a' && c <= 'z') return t[c - 'a'];
	if (c >= 'A' && c <= 'Z') return t[c - 'A'];
	return c >= '0' && c <= '9' ? c : 0;
}
static int empieza(const char *s, const char *q)        /* alguna palabra de s empieza por q */
{
	for (; *s; s++) {
		int i = 0;
		const char *p = s;
		for (; q[i] && *p; p++) { const char k = cifra_de(*p); if (!k) continue; if (k != q[i]) break; i++; }
		if (!q[i]) return 1;
		while (*s && *s != ' ') s++;
		if (!*s) break;
	}
	return 0;
}
int aj_busca(const char *q, uint8_t *ix, int max)
{
	int n = 0;
	if (!q[0]) return 0;
	for (int i = 0; i < n_ajustes && n < max; i++) if (empieza(ajuste[i].nombre, q)) ix[n++] = (uint8_t)i;
	for (int i = 0; i < n_ajustes && n < max; i++) if (!empieza(ajuste[i].nombre, q) && empieza(aj_grupo[ajuste[i].grupo], q)) ix[n++] = (uint8_t)i;
	return n;
}

int aj_luz_ms(const ajustes_t *a) { return a->luz <= N(luces) ? luces_s[a->luz] * 1000 : 0; }
