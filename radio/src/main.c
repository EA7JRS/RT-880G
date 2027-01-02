/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La emisora en la RT-880G. SOLO RECEPCIÓN. Los ajustes se guardan en la flash externa, solo en nuestras zonas
 * y con la calibración protegida por el propio chip (docs/GUARDADO.md).
 * La lógica y las pantallas son las de emisora/, las mismas que se prueban en el PC y en el navegador (sim/web.c). */
#include <string.h>
#include "drivers.h"
#include "hal.h"
#include "regs.h"
#include "placa.h"
#include "si_fm.h"
#include "audio.h"
#include "modem.h"
#include "vorid.h"
#include "rds.h"
#include "baja.h"
#include "paso8k.h"
#include "sinad.h"
#include "silen.h"
#include "reloj.h"
#include "ax25.h"
#include "afsk12.h"
#include "geo.h"
#include "oidas.h"
#include "kiss.h"
#include "mdc.h"
#include "mdc_names.h"
#include "cable.h"
#include "dsc.h"
#include "same.h"
#include "faros.h"
#include "gps.h"
#include "mando.h"
#include "memoria.h"
#include "satelites.h"
#include "simb.h"
#include "reposo.h"
#include "afina.h"

#ifndef RADIO_VERSION
#define RADIO_VERSION "dev"
#endif

static mando_t m;
static teclas_t t;
static refresco_t r;
static memoria_estado_t me;
static uint8_t trama[1];                /* sin emisión: aprs_tic() no escribe con la TX cerrada, y en 1 byte no cabe ninguna trama */
static const memoria_t mem[] = {
	{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u, 0 } },
	/* APRS de onda corta (300 bd, USB, por el receptor SI4732): frecuencias de DIAL con tonos 1600/1800, del plan
	 * canonico del ecosistema (aprs-core docs/HF_APRS.md). 30 m es el canal principal; 17-12 m, experimentales. */
	{ "APRS 30m", {  10147600u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "APRS 40m", {   7047600u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "APRS 20m", {  14099600u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "APRS 17m", {  18104300u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "APRS 15m", {  21104300u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "APRS 12m", {  24924300u, 0, 0, M_APRS, 0, 100u, 0 } },
	{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u, 0 } },
};

/* analog.c (VOX) cuenta en las unidades de WAVE-X+: 84 000 por milisegundo */
static uint32_t ms_total;
static reposo_t reposo_lcd;                /* reposo de la pantalla con la luz apagada (reposo.h) */
static bool guarda_ok, pila_bien = true;  /* la flash se puede escribir; la batería da para escribir */
uint32_t board_ticks(void) { return ms_total * 84000u; }      /* TICK_MS de core/port/src/board.h */

/* El teclado, la PTT y el GPS se atienden también DENTRO de refrescar(), entre franja y franja: a 8 MHz pintar la
 * pantalla lleva unos 0,6 s, y leyendo el teclado solo en el bucle se perdían las pulsaciones (2026-12-29). Aquí solo
 * se apuntan los gestos; mando_tecla() se llama en el bucle, con la pantalla ya pintada. */
static bool adc, con_audio;
static uint8_t dec_ahora;               /* el decodificador que pide la emisora (escucha.h): con DEC_APRS12, el audio va al módem */
static int lee_adc(unsigned canal) { return con_audio ? audio_canal(canal) : adc ? adc_read(canal) : -1; }
static afina_t afina;                   /* el HICK afinado con el GPS (afina.h) */
static bool sinad_nueva, sinad_va;
static paso8k_t sinad_paso;
static void turno_limpio(void);
/* El medidor de SINAD de WAVE-X+ (sinad.h) con el audio de PA5, mientras se ve DIAG en FM. Quita justo 1000 Hz durante un
 * segundo, así que el error del reloj cuenta: con 400 ppm, medio hercio, se comería la medida. Lo corrige lo medido con el GPS */
static void mide_sinad(const int16_t *x, int n)
{
	int16_t y[128];
	sinad_res_t s;
	if (!sinad_feed(y, paso_8k(&sinad_paso, afina.medidas ? afina.error_ppm : 0, x, n, y), &s)) return;
	diag_t *d = &m.v.diag;
	d->hay_sinad = s.tone_pct >= 20; d->sinad10 = (int16_t)s.sinad10; d->psof10 = (int16_t)s.psof10;
	sinad_nueva = true;
}
/* El audio de PA5 que ha dejado el DMA, al decodificador de APRS de 1200 bd (modem.c). mando_tic() saca las tramas.
 * Se llama en cada vuelta y entre las bandas de la pantalla, para que el anillo de 43 ms no se llene */
static uint64_t af_s2;                  /* lo que sale del receptor por PA5, para la traza: suma de cuadrados y muestras */
static uint32_t af_n;
/* MDC-1200 (mdc.h): en FM de voz, la ráfaga de identificación. Lo recibido se muestra y se dice por el cable; nada más */
static mdc_rx_t mdc_rx;
static mdc_t mdc_ult;
static bool mdc_va, mdc_hay;
static void escucha_audio(void)
{
	static int16_t x[128];
	for (int n; (n = audio_lee(x, (int)(sizeof x / sizeof x[0]))) > 0; ) {
		for (int i = 0; i < n; i++) af_s2 += (uint32_t)((int32_t)x[i] * x[i]);
		af_n += (uint32_t)n;
		if (dec_ahora == DEC_APRS12) modem_audio(DEC_APRS12, x, n);
		else if (dec_ahora == DEC_ACARS) acars_muestras(x, n);
		else if (dec_ahora == DEC_VOR) { static baja_t b; int16_t y[128]; vorid_muestras(y, baja_8k(&b, x, n, y)); }
		else if (m.v.cual == P_DIAG && dec_ahora == DEC_NADA) {
			if (!sinad_va) { turno_limpio(); sinad_va = true; }
			mide_sinad(x, n);
		} else if (mdc_va && dec_ahora == DEC_NADA) {
			for (int i = 0; i < n; i++) if (mdc_muestra(&mdc_rx, x[i], &mdc_ult)) mdc_hay = true;
		}
	}
}
/* El audio del último tramo, eficaz, en cuentas del ADC (0 a 2047; un tono a fondo de escala, 1447). Dice si el receptor
 * saca audio aunque el altavoz esté callado: en AM, lo que separa «no llega señal» de «llega y no se oye». −1, sin medida */
static int af_eficaz(void)
{
	if (!af_n) return -1;
	uint32_t m2 = (uint32_t)(af_s2 / af_n), raiz = 0;
	for (uint32_t b = 1u << 30; b; b >>= 2) { if (m2 >= raiz + b) { m2 -= raiz + b; raiz = (raiz >> 1) + b; } else raiz >>= 1; }
	af_s2 = 0; af_n = 0;
	return (int)(raiz >> 4);                   /* audio_lee() da las 12 bits del ADC por 16 */
}
/* La RAM que se turnan el de APRS, el de VOR y el SINAD (radio.ld): a cero antes de que empiece el otro */
/* La pila, medida: startup no la marca, así que se marca aquí lo que aún no se ha tocado */
#define PILA_MARCA 0x880DA7A5u
extern uint32_t _ebss[], _estack[];
static void pila_marca(void)    /* antes de encender las interrupciones: por debajo del puntero de pila no hay nada */
{
	uintptr_t sp;
	__asm volatile ("mov %0, sp" : "=r"(sp));
	for (uint32_t *p = _ebss; (uintptr_t)p < sp - 64; p++) *p = PILA_MARCA;
}
static void pon_txt(const char *s);
static void pon_num(const char *k, int v);
static void dice_pila(void)
{
	const uint32_t *p = _ebss;
	while (p < _estack && *p == PILA_MARCA) p++;
	pon_num("stack ", (int)((_estack - p) * 4)); pon_num(" of ", (int)((_estack - _ebss) * 4)); pon_txt("\r\n");
}
static void turno_limpio(void)
{
	extern uint32_t __start_turno[], __stop_turno[];
	for (uint32_t *p = __start_turno; p < __stop_turno; p++) *p = 0;
}
static pulsa_t cola[8];
static uint8_t cola_n, ptt_vista;
static uint32_t gps_frases;             /* '$' del GPS: sin ninguno a los 10 s, es una RT-880 sin GPS (o el GPS no va) */
static uint32_t tecla_t0, ptt_antes = 1;
static uint32_t gps_ultimo;             /* ciclos del último byte del GPS */
static int afina_pasos;                 /* lo que ha cambiado: el cable lo dice en el bucle */

static void sondea(void)
{
	for (int c; (c = gps_getc(0)) >= 0; ) {
		const uint32_t ahora = cycles();
		if (c == '$' && ahora - gps_ultimo > AFINA_HUECO_MS * 1000u * cycles_per_us()) {   /* empieza la ráfaga del segundo */
			const int p = afina_rafaga(&afina, ahora, 1000000u * cycles_per_us());
			if (p && reloj_retoca(p) >= 0) afina_pasos += p;
		}
		gps_ultimo = ahora;
		gps_byte((char)c);
		if (c == '$') gps_frases++;
	}
	escucha_audio();
	const uint32_t ahora = cycles(), por_ms = 1000u * cycles_per_us();
	if (ahora - tecla_t0 < 10u * por_ms) return;            /* cada 10 ms o más */
	const uint32_t ms = (ahora - tecla_t0) / por_ms;
	tecla_t0 = ahora;
	wdt_feed();
	const int lat = lee_adc(ADC_SIDE);
	const pulsa_t p = teclas_lee(&t, placa_teclas(lat), ms > 60u ? 60u : ms);
	if (p.gesto && cola_n < sizeof cola / sizeof cola[0]) cola[cola_n++] = p;
	const uint32_t ptt = pin_read(P_PTT);
	if (!ptt && ptt_antes) ptt_vista = 1;
	ptt_antes = ptt;
}

static void dibuja(lienzo_t *l, const void *v) { pantalla(l, v); sondea(); }

/* El cable, en KISS (Settings > System > Cable): solo salen tramas KISS; la traza de texto calla, que para el programa
 * del PC sería basura. Todo el texto de este archivo pasa por texto_putc() */
static bool kiss_va;
static kiss_rx_t kiss_rx;
static kiss_par_t kiss_par = { 30, 63, 10, 10, 0 };      /* kiss_par_fabrica() */
uint16_t kiss_oidas, kiss_del_pc, kiss_malas;   /* tramas al PC; tramas del PC, sin emitir (emisión cerrada); y las que no eran AX.25 */
static void crudo(uint8_t c) { uart_putc((char)c); }
static void texto_putc(char c) { if (!kiss_va) uart_putc(c); }
#define uart_putc texto_putc
static void dice(const char *s) { while (*s) uart_putc(*s++); uart_putc('\r'); uart_putc('\n'); }
static void pon_txt(const char *s) { while (*s) uart_putc(*s++); }
static void pon_num(const char *k, int v)
{
	char b[12]; int n = 0; unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
	do b[n++] = (char)('0' + u % 10u); while (u /= 10u);
	pon_txt(k); if (v < 0) uart_putc('-');
	while (n) uart_putc(b[--n]);
}
/* Por qué ha arrancado: encendida a mano, o un reinicio que hay que investigar. Se borra para que el siguiente sea verdad */
static void pon_hex2(uint8_t v) { uart_putc("0123456789ABCDEF"[v >> 4]); uart_putc("0123456789ABCDEF"[v & 15]); }
static void pon_hex(uint16_t v) { for (int i = 12; i >= 0; i -= 4) uart_putc("0123456789ABCDEF"[v >> i & 15]); }
static void pon_mhz(uint32_t hz)
{
	pon_num("", (int)(hz / 1000000u)); uart_putc('.');
	for (uint32_t d = 100000u, f = hz % 1000000u; d; d /= 10u) uart_putc((char)('0' + f / d % 10u));
}
static void pon_deci(const char *k, int v) { pon_txt(k); if (v < 0) { uart_putc('-'); v = -v; } pon_num("", v / 10); uart_putc('.'); uart_putc((char)('0' + v % 10)); }
static void traza_sinad(uint32_t hz)    /* también como la de WAVE-X+ */
{
	const diag_t *d = &m.v.diag;
	pon_txt("sinad "); pon_mhz(hz);
	if (d->hay_sinad) { pon_deci(" ", d->sinad10); pon_deci(" dB  psof ", d->psof10); pon_num(" dB  dBm ", d->dbm); pon_txt("\r\n"); }
	else pon_txt(" no 1 kHz tone\r\n");
}
static int arranque(void)
{
	const uint32_t c = boot_info.crm_ctrlsts;
	return c & 0x60000000u ? ARR_CUELGUE : c & 0x08000000u ? ARR_ENCENDIDA : c & 0x10000000u ? ARR_PROGRAMA : ARR_OTRO;
}
static void dice_arranque(void)
{
	static const char *const por[] = { "arranque: sin causa conocida", "arranque: encendida", "arranque: PERRO GUARDIAN (se colgo)", "arranque: reinicio del programa" };
	dice(por[arranque()]);
	CRM_CTRLSTS |= 1u << 24;
}
/* Las tramas APRS, por el cable (oidas.h). El nivel, el más alto mientras entraba: se apunta cada 20 ms */
static oidas_t oidas;
static int16_t trama_dbm = -160;
static uint16_t trama_ms;
static void nivel_trama(int dbm)
{
	if (!modem_ocupado()) { if (trama_ms < 3000) trama_ms += SILEN_MS; return; }
	if (trama_ms >= 200 || dbm > trama_dbm) trama_dbm = (int16_t)dbm;        /* empieza otra, o sube */
	trama_ms = 0;
}
static void traza_aprs(bool ya);
static void al_oir(const uint8_t *f, int len)
{
	oida_t o;
	if (kiss_va) {                          /* KISS: la trama, tal cual y ya. La misma por AX.25 y por su bloque de FX.25 es una */
		static uint16_t antes_fcs, antes_len, antes_ms;
		const uint16_t fcs = ax25_fcs(f, len);
		if (fcs == antes_fcs && len == antes_len && (uint16_t)(ms_total - antes_ms) < OIDAS_TARDE_MS) return;
		antes_fcs = fcs; antes_len = (uint16_t)len; antes_ms = (uint16_t)ms_total;
		if (len <= KISS_MAX) { kiss_saca(f, len, crudo); kiss_oidas++; }
		return;
	}
	if (!oidas_lee(&o, f, len)) return;
	o.ms = (uint16_t)ms_total; o.fcs = ax25_fcs(f, len); o.dbm = trama_dbm;
	char de[10];
	oidas_nombre(o.de, de);
	const int i = est_busca(&m.aprs.est, de);
	int32_t la, lo;
	if (i >= 0 && m.aprs.est.e[i].lat != APRS_NOPOS && gps_best(&la, &lo)) o.metros = (int32_t)geo_metres_e5(la, lo, m.aprs.est.e[i].lat, m.aprs.est.e[i].lon);
	if (!oidas_mete(&oidas, &o)) { traza_aprs(true); (void)oidas_mete(&oidas, &o); }
}
static void traza_aprs(bool ya)
{
	static const char *const forma[] = { " ax25", " fx25", " il2p" }, *const como[] = { " clean", " bits", " fec" };
	oida_t o;
	char de[10], via[10];
	if (!oidas_saca(&oidas, ms_total, ya, &o)) return;
	oidas_nombre(o.de, de); oidas_nombre(o.via, via);
	int c = 0;
	const int k = afsk12_forma(o.fcs, o.len, &c);
	pon_txt("aprs "); pon_mhz(vfo_ahora(&m.vfo)->hz); uart_putc(' '); pon_txt(de);
	pon_txt(k >= 0 && k < 3 ? forma[k] : " ?"); pon_txt(k >= 0 ? como[c] : " ?");
	pon_num(" dBm ", o.dbm);
	if (o.metros >= 0) pon_deci(" km ", (int)((o.metros + 50) / 100)); else pon_txt(" km -");
	pon_txt(" via "); pon_txt(via[0] ? via : "-"); pon_txt("\r\n");
}
/* Una línea por segundo con lo que mide el receptor. La misma, palabra por palabra, que la de WAVE-X+ con Cable = Debug log
 * (src/radio.c, rx_trace): tools/traza.py lee las dos radios */
static void traza(uint32_t hz, modo_t modo, int dbm, const placa_rx_t *rx, int sql, bool abierto)
{
	static const char *const que[N_MODOS] = { "fm ", "am ", "lsb ", "usb ", "cw ", "fm ", "bc " };
	pon_txt(que[modo]); pon_mhz(hz); pon_num(" dBm ", dbm); pon_num(" noise ", rx->ruido); pon_num(" glitch ", rx->glitch); pon_num(" snr ", rx->snr);
	pon_num(" quiet ", rx->suelo); pon_num(" gain ", rx->ganancia);
	const int af = af_eficaz();
	if (af >= 0) pon_num(" af ", af);
	pon_num(" sq ", sql); pon_txt(abierto ? " open" : " shut");
	if (dec_ahora == DEC_ACARS) { pon_num(" acars ", (int)acars_cuenta.buenos); pon_num("/", (int)acars_cuenta.bloques); }
	if (dec_ahora == DEC_VOR) { pon_txt(" ident "); pon_txt(vorid.id[0] ? vorid.id : "-"); }
	pon_txt("\r\n");
}

int main(void)
{
	pila_marca();
	hal_init();
	const bool rapido = reloj_120mhz();
	if (rapido) hal_clock_mhz(120);
	bk_pins();
	bk_off(BK_A);                           /* cuanto antes: los dos chips dormidos */
	bk_off(BK_B);
	stack_paint();
	turno_limpio();
	pin_output(P_ANT_RELAY, false, false);
	pin_output(P_AUDIO_SRC, false, false);  /* audio del BK4819 */
	pin_output(P_SPK_EN, false, false);     /* amplificador: sin esto PF8 no es salida y el altavoz no suena nunca (2026-12-29) */
	pin_output(P_KEY_LIGHT, true, false);
	pin_analog(P_AUDIO_IN, PULL_NONE);
	pin_analog(P_BATTERY, PULL_NONE);
	pin_analog(P_SIDE_KEYS, PULL_NONE);
	adc = adc_init();
	con_audio = adc && audio_inicio(rapido ? 120u : 8u);
	placa_inicio();
	placa_pantalla();

	/* flash (docs/GUARDADO.md): se lee todo; se guarda solo si la batería está bien, la zona es nuestra y la calibración
	 * queda protegida por el propio chip (nor_inicio). placa_nor solo deja escribir en nuestras zonas */
	const int dv0 = placa_bateria_dv(lee_adc(ADC_BATTERY));
	const bool pila0 = dv0 >= BATERIA_GUARDA_DV;
	placa_nor_escritura(pila0);
	const nor_estado_t ne = nor_inicio(&placa_nor, pila0);
	guarda_ok = ne == NOR_BIEN;
	placa_nor_escritura(guarda_ok && pila0);
	memoria_arranca(&me, &m, &nor, mem, (int)(sizeof mem / sizeof mem[0]), 1);
	kiss_va = m.aj.cable == 1;              /* con el cable en KISS no sale ni el saludo: para el programa del PC sería basura */
	dice("RT-880G emisora " RADIO_VERSION " (solo recepcion)");
	dice_arranque();
	dice(rapido ? "reloj 120 MHz (PLL)" : "reloj 8 MHz (el PLL no arranco)");
	dice(con_audio ? "audio de PA5 por DMA a 12 kHz (APRS 1200)" : "sin audio en el procesador (el ADC no arranco)");
	if (!guarda_ok) memoria_cierra(&me, &m, ne == NOR_AUSENTE ? "Flash: no contesta" : !pila0 ? "NOT SAVING: LOW BATTERY" : nor_motivo(ne));
	dice(guarda_ok ? "flash: se guarda; calibracion protegida por el chip" : !pila0 ? "flash: sin guardar, bateria baja" : nor_motivo(ne));
	satelites_inicio(&nor); faros_inicio(&nor); simb_inicio(&nor);
	teclas_inicio(&t);
	r.valida = 0;
	m.v.tx_abierta = 0;
	m.sin_manipulador = 1;                  /* sin emisión no hay manipulador: en CW las laterales cambian modo, banda... */
	m.v.dbm = -130;
	gps_open(9600);
	cable_inicio();
	placa_luz(true);

	uint32_t t0 = cycles(), nivel = 0, pinta = 0, bat = 5000, latido = 0, trazado = 0;
	bool senal = false;
	tecla_t0 = t0;
	for (;;) {
		wdt_feed();
		sondea();
		for (unsigned i = 0; i < cola_n; i++) mando_tecla(&m, cola[i]);
		cola_n = 0;
		if (ptt_vista) { ptt_vista = 0; mando_ptt(&m); }      /* solo avisa de que la emisión está cerrada */
		const uint32_t ahora = cycles(), por_ms = 1000u * cycles_per_us();
		if (ahora - t0 < por_ms) continue;
		const uint32_t ms = (ahora - t0) / por_ms;
		t0 += ms * por_ms;
		ms_total += ms;

		gps_tick(ms);
		if (ms_total >= 10000u && ms_total - ms < 10000u) {      /* con la versión y la flash otra vez: si el puerto aparece tarde, lo del arranque se pierde */
			dice("RT-880G emisora " RADIO_VERSION " (solo recepcion)");
			dice_arranque();
			dice(guarda_ok ? "flash: se guarda" : "flash: NO se guarda");
		}
		if (ms_total / 60000u != (ms_total - ms) / 60000u || (ms_total >= 10000u && ms_total - ms < 10000u)) {     /* a los 10 s y cada minuto */
			dice_pila();
			dice(gps_frases ? "GPS: contesta (RT-880G)" : "GPS: no contesta (RT-880 sin GPS, o el GPS no va)");
		}
		static uint8_t medidas;
		if (afina_pasos || (medidas != afina.medidas && !medidas)) {      /* el HICK, retocado con el GPS: error medido (ppm) y HICKTRIM; la primera medida, también si ya estaba bien */
			medidas = afina.medidas;
			pon_num("HICK con el GPS: error ppm ", afina.error_ppm); pon_num("  HICKTRIM ", reloj_trim()); pon_txt(afina_pasos ? "  corregido\r\n" : "  bien\r\n");
			afina_pasos = 0;
		}
		mando_al_oir = al_oir;
		if (kiss_va != (m.aj.cable == 1)) {     /* el cable cambia de uso: lo que había a medias, fuera */
			if (!kiss_va) traza_aprs(true);
			kiss_va = m.aj.cable == 1;
			memset(&kiss_rx, 0, sizeof kiss_rx); kiss_par_fabrica(&kiss_par);
			if (!kiss_va) dice("cable: traza");
		}
		for (int c; (c = cable_lee()) >= 0; ) {         /* lo que manda el PC */
			if (!kiss_va) continue;         /* con la traza no se atiende nada */
			const int n = kiss_byte(&kiss_rx, (uint8_t)c);
			if (!n) continue;
			const kiss_que_t q = kiss_mira(&kiss_par, kiss_rx.b, n);
			if (q == KISS_MALA) kiss_malas++;
			if (q == KISS_DATOS) { kiss_del_pc++; mando_aviso(&m, "KISS: TX LOCKED"); }     /* la emisión está cerrada: la trama no sale */
		}
		(void)mando_tic(&m, ms, trama, (int)sizeof trama);   /* lo que quisiera emitir se descarta: no hay emisión */

		const sintonia_t q = mando_sintonia(&m);
		{                                       /* ACARS: cada mensaje, por el cable */
			static uint32_t visto;
			if (m.acars_n != visto) {
				const acars_t *a = &m.acars[0].m;
				visto = m.acars_n;
				pon_txt("acars "); pon_mhz(q.hz); uart_putc(' '); pon_txt(a->matricula); uart_putc(' '); pon_txt(a->vuelo[0] ? a->vuelo : "-"); uart_putc(' '); pon_txt(a->etiqueta);
				pon_txt(a->de_tierra ? " UP " : " DN ");
				for (int i = 0; i < a->n && i < 100; i++) uart_putc(a->texto[i] == '\n' ? '|' : a->texto[i]);
				pon_txt("\r\n");
			}
		}
		if (q.dec != dec_ahora) {              /* al cambiar, el decodificador desde cero */
			if (dec_ahora == DEC_SAME) same_reset();        /* antes de soltar la zona: lo que tenía a medias no vale */
			dec_ahora = q.dec;
			modem_audio(DEC_NADA, 0, 0);
			sinad_va = false;
			if (q.dec == DEC_APRS12 || q.dec == DEC_VOR || q.dec == DEC_DSC || q.dec == DEC_SAME || q.dec == DEC_ACARS) turno_limpio();
			if (q.dec == DEC_ACARS) acars_inicio();
			if (q.dec == DEC_DSC) dsc_start();
			if (q.dec == DEC_VOR) vorid_inicio(); else modem_audio((dec_t)q.dec, 0, 0);
		}
		escucha_audio();
		traza_aprs(false);
		const bool wfm = q.modo == M_WFM;
		lineal_t lin;                           /* AM, banda lateral y telegrafía: por debajo de 28 MHz les falta el SI4732 */
		const bool es_lin = lineal_de(q.modo, q.hz, &m.aj, &lin);
		const bool hay = placa_sintoniza(q.hz, receptor_de(q.hz, q.modo) == RX_BK4819, es_lin ? &lin : 0, q.modo == M_APRS && q.dec == DEC_APRS12, m.aj.trim);
		placa_audio_si(wfm);
		{                                       /* de dónde sale la hora: se dice por el cable cada vez que cambia */
			static const char *const de[] = { "none", "GPS", "APRS", "hand", "RDS", "RTC" };
			static uint8_t antes;
			if (gps.time_src != antes && gps.time_src < 6) { antes = gps.time_src; pon_txt("clock: "); pon_txt(de[antes]); pon_txt("\r\n"); }
		}
		{                                       /* MDC-1200: solo en FM de voz por el BK4819 */
			const bool va = hay && q.modo == M_FM && q.dec == DEC_NADA && receptor_de(q.hz, q.modo) == RX_BK4819;
			if (va && !mdc_va) mdc_inicio(&mdc_rx);
			mdc_va = va;
			if (mdc_hay) {
				static const char hex[] = "0123456789ABCDEF";
				char s[28] = "MDC ", *p = s + 4;        /* «MDC 6513 PTT start»: la unidad y la operación, con los nombres de WAVE-X+ */
				mdc_hay = false;
				for (int i = 12; i >= 0; i -= 4) *p++ = hex[mdc_ult.unidad >> i & 15];
				*p++ = ' ';
				mdc_name(mdc_ult.orden, mdc_ult.arg, p);
				mando_aviso(&m, s);
				pon_txt("mdc "); pon_mhz(q.hz); pon_txt(" op "); pon_hex2(mdc_ult.orden); pon_txt(" arg "); pon_hex2(mdc_ult.arg); pon_txt(" unit "); pon_hex(mdc_ult.unidad); pon_txt(" st "); pon_hex2(mdc_ult.estado); pon_txt("\r\n");
			}
		}
		if (wfm) {                              /* radio comercial: el SI4732 */
			(void)si_fm_pon(q.hz, q.busca);
			const uint32_t f = si_fm_tic(ms);
			if (f) mando_emisora(&m, f == 1 ? 0 : f);
		} else si_fm_apaga();
		if (wfm && (nivel += ms) >= 100) {
			nivel = 0;
			int dbm = -130, snr = 0;
			const bool oye = si_fm_nivel(&dbm, &snr);
			m.v.diag.snr = (uint8_t)(snr < 0 ? 0 : snr);
			mando_senal(&m, dbm, oye);
			placa_altavoz_si(oye && !q.mudo);
			senal = oye;
			if ((trazado += 100) >= 1000) {
				trazado = 0;
				if (si_fm_fallo()) dice("fm: el SI4732 no contesta");
				else if (oye) { pon_txt("bc "); pon_mhz(q.hz); pon_num(" dBm ", dbm); pon_num(" snr ", snr); uint16_t gr, li; rds_counts(&gr, &li); pon_num(" rds ", gr); pon_num(" ok ", li); pon_txt("\r\n"); }
			}
		} else if (!wfm && (nivel += ms) >= SILEN_MS) {        /* nivel y silenciador cada 20 ms, como WAVE-X+ */
			nivel = 0;
			int dbm = -130; bool abierto = false;
			placa_rx_t rx = { 0, 0, 0, 0, 0 };
			if (hay) placa_nivel(&dbm, &abierto, m.aj.son.sql, &rx);
			if (hay && dec_ahora == DEC_APRS12) nivel_trama(dbm);
			if ((trazado += SILEN_MS) >= 1000) {
				trazado = 0;
				if (hay) traza(q.hz, q.modo, dbm, &rx, m.aj.son.sql, abierto);
				else if (receptor_de(q.hz, q.modo) == RX_BK4819) { pon_txt("norx "); pon_mhz(q.hz); pon_num(" mode ", q.modo); pon_num(" why ", placa_sin_rx()); pon_txt("\r\n"); }
				uint16_t pu[3], le[3];          /* AM, banda lateral y telegrafía: un registro que no devuelve lo escrito */
				static uint16_t visto;
				const bool mal = es_lin && !bk_lineal_leido(pu, le);
				if (!mal) visto = 0;
				else if ((le[0] ^ le[1] ^ le[2]) != visto && ((visto = (uint16_t)(le[0] ^ le[1] ^ le[2])), 1)) { pon_txt("reg 47 "); pon_hex(pu[0]); uart_putc('/'); pon_hex(le[0]); pon_txt(" 43 "); pon_hex(pu[1]); uart_putc('/'); pon_hex(le[1]); pon_txt(" 7E "); pon_hex(pu[2]); uart_putc('/'); pon_hex(le[2]); pon_txt("\r\n"); }
			}
			/* S-meter: en la radio, con el canal vacío, el RSSI del BK4819 marca −84 dBm (2026-12-30: ruido 75, glitch
			 * ~110), que en la escala IARU es S7. Sin señal (silenciador cerrado) no hay nada que medir: S0. Con el
			 * DM-32 al lado marca de −10 a +15 dBm, lo que cuadra con 5 W a un metro */
			m.v.diag.ruido = (uint8_t)rx.ruido; m.v.diag.glitch = (uint8_t)rx.glitch; m.v.diag.snr = (uint8_t)rx.snr; m.v.diag.vacio = rx.suelo; m.v.diag.ganancia = rx.ganancia; m.v.diag.dbm = (int16_t)dbm;
			mando_senal(&m, hay && abierto ? dbm : -140, hay && abierto);
			placa_altavoz(hay && abierto && !q.mudo);
			senal = hay && abierto;
		}
		if ((bat += ms) >= 5000 && adc) {
			bat = 0;
			const int raw = lee_adc(ADC_BATTERY), b = placa_bateria(raw), dv = placa_bateria_dv(raw);
			if (b >= 0) m.v.bateria = (uint8_t)b;
			m.v.diag.pila_dv = (uint8_t)(dv < 0 ? 0 : dv); m.v.diag.libre = (uint16_t)stack_free();
			if (dv >= 0) { pila_bien = dv >= BATERIA_GUARDA_DV; placa_nor_escritura(guarda_ok && pila_bien); }
		}
		if (sinad_nueva) { sinad_nueva = false; traza_sinad(q.hz); }
		if (m.v.cual != P_DIAG || q.modo != M_FM) { m.v.diag.hay_sinad = 0; if (m.v.cual != P_DIAG) sinad_va = false; }
		{                                       /* lo que enseña DIAG */
			diag_t *d = &m.v.diag;
			d->hay = 1; d->rec = wfm ? 2 : hay; d->sql = (uint8_t)m.aj.son.sql; d->reloj120 = rapido; d->guarda = guarda_ok && pila_bien;
			d->gps = gps_frases != 0; d->arranque = (uint8_t)arranque(); d->hick = afina.medidas != 0; d->hick_ppm = (int16_t)(afina.error_ppm > 32767 ? 32767 : afina.error_ppm < -32767 ? -32767 : afina.error_ppm);
			d->s = ms_total / 1000u;
		}
		(void)memoria_tic(&me, &m, &nor, ms, guarda_ok && pila_bien);   /* nunca se transmite: solo la batería lo para */
		/* LED verde: fijo con señal (silenciador abierto); sin ella, un destello corto cada 2 s, como la 1.16 en espera */
		latido = (latido + ms) % 2000u;
		placa_led(senal || latido < 60u);
		{                                       /* Backlight: se apaga sola; una tecla la enciende */
			const bool luz = mando_luz(&m);
			const int paso = reposo_paso(&reposo_lcd, luz, ms_total);
			if (paso == REPOSO_DESPERTAR) { placa_despertar(); pinta = 200; }   /* y se pinta lo que cambió mientras dormía */
			if (paso == REPOSO_DORMIR) placa_dormir(); else placa_luz(luz);
		}
		pin_write(P_KEY_LIGHT, mando_luz_teclas(&m));
		if ((pinta += ms) >= 200 && !reposo_lcd.dormida) { pinta = 0; refrescar(&r, dibuja, &m.v, placa_envia, 0); }   /* dormida, sin tráfico por el SPI */
	}
}
