/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La emisora en la RT-880G. Primera versión: SOLO RECEPCIÓN (FM por el BK4819 A) y la flash SOLO LECTURA.
 * La lógica y las pantallas son las de emisora/, las mismas que se prueban en el PC y en el navegador (sim/web.c). */
#include <string.h>
#include "drivers.h"
#include "hal.h"
#include "placa.h"
#include "ax25.h"
#include "dsc.h"
#include "faros.h"
#include "gps.h"
#include "mando.h"
#include "memoria.h"
#include "satelites.h"
#include "simb.h"

#ifndef RADIO_VERSION
#define RADIO_VERSION "dev"
#endif

static mando_t m;
static teclas_t t;
static refresco_t r;
static memoria_estado_t me;
static uint8_t trama[AX25_MAX];
static const memoria_t mem[] = {
	{ "APRS R1", { 144800000u, 0, 0, M_APRS, 0, 12500u } },
	{ "ISS VOICE", { 145800000u, 0, 0, M_FM, 0, 12500u } },
};

/* analog.c (VOX) cuenta en las unidades de WAVE-X+: 84 000 por milisegundo */
static uint32_t ms_total;
uint32_t board_ticks(void) { return ms_total * 84000u; }      /* TICK_MS de core/port/src/board.h */

static void dice(const char *s) { while (*s) uart_putc(*s++); uart_putc('\r'); uart_putc('\n'); }

int main(void)
{
	hal_init();
	bk_pins();
	bk_off(BK_A);                           /* cuanto antes: los dos chips dormidos */
	bk_off(BK_B);
	stack_paint();
	pin_output(P_ANT_RELAY, false, false);
	pin_output(P_AUDIO_SRC, false, false);  /* audio del BK4819 */
	pin_output(P_KEY_LIGHT, true, false);
	pin_analog(P_AUDIO_IN, PULL_NONE);
	pin_analog(P_BATTERY, PULL_NONE);
	pin_analog(P_SIDE_KEYS, PULL_NONE);
	const bool adc = adc_init();
	placa_inicio();
	placa_pantalla();
	dice("RT-880G emisora " RADIO_VERSION " (solo recepcion)");

	/* flash: se lee todo; puede = 0, y además placa_nor no deja pasar ninguna orden de escritura */
	const nor_estado_t ne = nor_inicio(&placa_nor, 0);
	memoria_arranca(&me, &m, &nor, mem, (int)(sizeof mem / sizeof mem[0]), 1);
	memoria_cierra(&me, &m, ne == NOR_AUSENTE ? "Flash: no contesta" : "Solo lectura: sin guardar");
	satelites_inicio(&nor); faros_inicio(&nor); simb_inicio(&nor);
	dsc_start();
	teclas_inicio(&t);
	r.valida = 0;
	m.v.tx_abierta = 0;
	m.v.dbm = -130;
	gps_open(9600);
	placa_luz(true);

	uint32_t t0 = cycles(), nivel = 0, tecla = 0, pinta = 0, bat = 5000, antes_ptt = 1;
	for (;;) {
		wdt_feed();
		for (int c; (c = gps_getc(0)) >= 0; ) gps_byte((char)c);
		const uint32_t ahora = cycles(), por_ms = 1000u * cycles_per_us();
		if (ahora - t0 < por_ms) continue;
		const uint32_t ms = (ahora - t0) / por_ms;
		t0 += ms * por_ms;
		ms_total += ms;

		if ((tecla += ms) >= 10) {              /* teclado cada 10 ms */
			const int lat = adc ? adc_read(ADC_SIDE) : -1;
			const pulsa_t p = teclas_lee(&t, placa_teclas(lat), tecla);
			tecla = 0;
			if (p.gesto) mando_tecla(&m, p);
			const uint32_t ptt = pin_read(P_PTT);
			if (!ptt && antes_ptt) mando_ptt(&m);   /* solo avisa de que la emisión está cerrada */
			antes_ptt = ptt;
		}
		gps_tick(ms);
		(void)mando_tic(&m, ms, trama, (int)sizeof trama);   /* lo que quisiera emitir se descarta: no hay emisión */

		const sintonia_t q = mando_sintonia(&m);
		const bool fm = q.modo == M_FM || q.modo == M_APRS;
		const bool hay = placa_sintoniza(q.hz, fm);
		if ((nivel += ms) >= 100) {             /* nivel y silenciador cada 100 ms */
			nivel = 0;
			int dbm = -130; bool abierto = false;
			if (hay) placa_nivel(&dbm, &abierto);
			mando_senal(&m, dbm, hay && abierto);
			placa_altavoz(hay && abierto && !q.mudo);
		}
		if ((bat += ms) >= 5000 && adc) {
			bat = 0;
			const int b = placa_bateria(adc_read(ADC_BATTERY));
			if (b >= 0) m.v.bateria = (uint8_t)b;
		}
		(void)memoria_tic(&me, &m, &nor, ms, 0);
		if ((pinta += ms) >= 100) { pinta = 0; refrescar(&r, pantalla, &m.v, placa_envia, 0); }
	}
}
