/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Radio FM comercial con el SI4732 (docs/drivers/04, AN332). Solo recepción: el SI4732 no emite.
 * I2C por software a unos 100 kHz, como el diagnóstico. Lo largo (cristal, sintonía, búsqueda) no bloquea:
 * si_fm_tic() lo va mirando desde el bucle. */
#include "si_fm.h"
#include "drivers.h"
#include "hal.h"
#include "rds.h"
#include "hora_rds.h"

#define ADDR 0x11u

static void scl(bool v) { pin_write(P_SI_SCL, v); delay_us(5); }
static void sda(bool v) { pin_write(P_SI_SDA, v); delay_us(2); }
static bool scl_alto(void)              /* admite que el chip alargue el reloj */
{
	scl(true);
	for (int i = 0; i < 200; i++) { if (pin_read(P_SI_SCL)) return true; delay_us(5); }
	return false;
}
static void start(void) { sda(true); scl(true); sda(false); delay_us(5); scl(false); }
static void stop(void)  { sda(false); scl(true); sda(true); delay_us(5); }
static bool wr(uint8_t b)
{
	for (int i = 7; i >= 0; i--) { sda((b >> i) & 1); if (!scl_alto()) return false; scl(false); }
	sda(true);
	if (!scl_alto()) return false;
	const bool ack = !pin_read(P_SI_SDA);
	scl(false);
	return ack;
}
static uint8_t rd(bool ack)
{
	uint8_t b = 0;
	sda(true);
	for (int i = 0; i < 8; i++) { scl_alto(); b = (uint8_t)((b << 1) | (pin_read(P_SI_SDA) ? 1 : 0)); scl(false); }
	sda(!ack); scl(true); scl(false); sda(true);
	return b;
}
static bool lee(uint8_t *r, unsigned n)
{
	start();
	if (!wr((uint8_t)(ADDR << 1 | 1u))) { stop(); return false; }
	for (unsigned i = 0; i < n; i++) r[i] = rd(i + 1 < n);
	stop();
	return true;
}
/* Una orden y su respuesta; espera CTS hasta `ms` milisegundos. false: sin ACK, sin CTS o con ERR. */
static bool orden(const uint8_t *c, unsigned n, uint8_t *r, unsigned nr, uint32_t ms)
{
	start();
	bool ok = wr((uint8_t)(ADDR << 1));
	for (unsigned i = 0; ok && i < n; i++) ok = wr(c[i]);
	stop();
	if (!ok) return false;
	uint8_t b[16];
	if (nr > sizeof b) nr = sizeof b;
	for (uint32_t t = 0; t <= ms * 10u; t++) {
		if (lee(b, nr ? nr : 1) && (b[0] & 0x80)) {
			if (b[0] & 0x40) return false;
			for (unsigned i = 0; i < nr; i++) r[i] = b[i];
			return true;
		}
		delay_us(100);
	}
	return false;
}
static bool propiedad(uint16_t p, uint16_t v)
{
	const uint8_t c[6] = { 0x12, 0, (uint8_t)(p >> 8), (uint8_t)p, (uint8_t)(v >> 8), (uint8_t)v };
	const bool ok = orden(c, 6, 0, 0, 10);
	delay_ms(10);                           /* la AN332: 10 ms, y el chip no avisa */
	return ok;
}

typedef enum { E_APAGADO, E_CRISTAL, E_LISTO, E_SINTONIZA, E_BUSCA, E_FALLO } estado_t;
static estado_t est;
static uint32_t t_ms, hz_puesto, hz_pedido;
static int8_t busca_dir;

static void suelta_bus(void) { pin_input(P_SI_SCL, PULL_NONE); pin_input(P_SI_SDA, PULL_NONE); }

void si_fm_apaga(void)
{
	if (est == E_APAGADO) return;
	if (est != E_FALLO) { static const uint8_t c[1] = { 0x11 }; (void)orden(c, 1, 0, 0, 5); }     /* POWER_DOWN */
	suelta_bus();                           /* no alimentar el chip por el bus */
	pin_write(P_SI_PWR, false);
	est = E_APAGADO; hz_puesto = 0; busca_dir = 0;
}

static bool enciende(void)
{
	pin_output(P_SI_PWR, true, false);
	delay_ms(100);
	pin_output(P_SI_SCL, true, true);
	pin_output(P_SI_SDA, true, true);
	delay_ms(1);
	static const uint8_t c[3] = { 0x01, 0x10, 0x05 };      /* POWER_UP: FM, cristal (XOSCEN), audio analógico */
	if (!orden(c, 3, 0, 0, 300)) { est = E_FALLO; suelta_bus(); pin_write(P_SI_PWR, false); return false; }
	est = E_CRISTAL; t_ms = 0;
	return true;
}

static bool configura(void)
{
	/* Como la 1.16 tras POWER_UP: GPO1 del SI4732 como salida y en alto (GPIO_CTL 80 02, GPIO_SET 81 02). Sin esto la
	 * radio comercial no se oía (2026-12-29); qué mueve GPO1 en la placa está por ver, probablemente la entrada de antena
	 * o el audio del SI4732 */
	static const uint8_t gctl[2] = { 0x80, 0x02 }, gset[2] = { 0x81, 0x02 };
	return orden(gctl, 2, 0, 0, 5) && orden(gset, 2, 0, 0, 5)
	    && propiedad(0x1100, 1)             /* deénfasis de 50 µs, el de Europa */
	    && propiedad(0x1400, 8750) && propiedad(0x1401, 10800) && propiedad(0x1402, 10)     /* búsqueda: 87,5-108 MHz, 100 kHz */
	    /* RDS: todos los grupos, con lo que dice el chip de los errores de A y B (los juzga rds.c); C y D, hasta 5 bits
	     * arreglados, que rds.c los quiere dos veces iguales */
	    && propiedad(0x1502, 0xFA01)
	    && propiedad(0x4000, 63);           /* volumen al máximo: manda el potenciómetro */
}

static bool sintoniza(uint32_t hz)
{
	const uint16_t f = (uint16_t)(hz / 10000u);
	const uint8_t c[5] = { 0x20, 0, (uint8_t)(f >> 8), (uint8_t)f, 0 };      /* FM_TUNE_FREQ */
	if (!orden(c, 5, 0, 0, 10)) return false;
	est = E_SINTONIZA; t_ms = 0; hz_puesto = hz;
	return true;
}

static bool stc(void)                   /* GET_INT_STATUS: hay que pedirlo para que STC se actualice */
{
	static const uint8_t c[1] = { 0x14 };
	uint8_t r[1];
	return orden(c, 1, r, 1, 5) && (r[0] & 0x01);
}

/* FM_RDS_STATUS: los grupos que haya en la cola del chip (llegan 11,4 por segundo y caben 25). tira: los de la emisora
 * anterior, fuera */
static void rds_lee(bool tira)
{
	for (int k = 0; k < 4; k++) {
		const uint8_t c[2] = { 0x24, (uint8_t)(tira ? 0x03 : 0x01) };
		uint8_t r[13];
		if (!orden(c, 2, r, sizeof r, 5) || tira || !r[3]) return;
		const uint8_t e = r[12];        /* errores: A en 7:6, B en 5:4; rds.c los quiere en 3:2 y 1:0 */
		const uint16_t blk = e >> 4 & 0x0Fu, a = (uint16_t)(r[4] << 8 | r[5]), b = (uint16_t)(r[6] << 8 | r[7]);
		const uint16_t cc = (uint16_t)(r[8] << 8 | r[9]), d = (uint16_t)(r[10] << 8 | r[11]);
		rds_group(blk, a, b, cc, d);
		/* EON (14A): rds.c, hecho para un chip que no avisa de los errores de C y D, quiere cada pieza dos veces
		 * seguidas, y las emisoras las mandan por turno: no salía nunca. Aquí el chip avisa: si han llegado limpias se
		 * le dan otra vez, con el bit 4 de B (TP de la otra red, que rds.c no usa) cambiado para que no sea «el mismo grupo» */
		if (b >> 11 == 14u << 1 && !(e & 0x3Fu)) rds_group(blk, a, b ^ 0x10u, cc, d);
		(void)hora_rds();               /* la hora de la emisora, si el GPS no ha dado ninguna */
		if (r[3] == 1) return;
	}
}

bool si_fm_pon(uint32_t hz, int busca)
{
	if (hz < 64000000u || hz > 108000000u) { si_fm_apaga(); return false; }
	hz_pedido = hz;
	if (est == E_APAGADO && !enciende()) return false;
	if (est == E_FALLO) return false;
	if (busca && !busca_dir && est == E_LISTO) {
		const uint8_t c[2] = { 0x21, (uint8_t)((busca > 0 ? 0x08 : 0) | 0x04) };      /* FM_SEEK_START, con vuelta */
		if (orden(c, 2, 0, 0, 10)) { est = E_BUSCA; busca_dir = (int8_t)busca; t_ms = 0; }
	}
	return true;
}

uint32_t si_fm_tic(uint32_t ms)
{
	switch (est) {
	case E_CRISTAL:
		if ((t_ms += ms) >= 500) {      /* la AN332: 500 ms de cristal antes de sintonizar */
			if (!configura() || !sintoniza(hz_pedido)) { si_fm_apaga(); est = E_FALLO; }
		}
		break;
	case E_SINTONIZA:
		if ((t_ms += ms) >= 30 && stc()) {      /* 30 ms antes de preguntar, por el ajuste de antena */
			static const uint8_t c[2] = { 0x22, 0x01 };     /* FM_TUNE_STATUS, borra STC */
			uint8_t r[8]; (void)orden(c, 2, r, 8, 5);
			est = E_LISTO; t_ms = 0; rds_lee(true);
		} else if (t_ms > 500) est = E_LISTO;
		break;
	case E_BUSCA:
		if ((t_ms += ms) >= 30 && stc()) {
			static const uint8_t c[2] = { 0x22, 0x01 };
			uint8_t r[8];
			uint32_t hz = 0;
			if (orden(c, 2, r, 8, 5) && (r[1] & 0x01) && !(r[1] & 0x80)) hz = ((uint32_t)r[2] << 8 | r[3]) * 10000u;     /* VALID, sin BLTF */
			est = E_LISTO; busca_dir = 0; t_ms = 0; rds_lee(true);
			if (hz) hz_puesto = hz_pedido = hz;
			return hz ? hz : 1;
		} else if (t_ms > 20000) { est = E_LISTO; busca_dir = 0; return 1; }
		break;
	case E_LISTO:
		if (hz_pedido != hz_puesto && !sintoniza(hz_pedido)) { si_fm_apaga(); est = E_FALLO; }
		else if (est == E_LISTO && (t_ms += ms) >= 40) { t_ms = 0; rds_lee(false); }
		break;
	default: break;
	}
	return 0;
}

bool si_fm_oye(void) { return est == E_LISTO; }
bool si_fm_fallo(void) { return est == E_FALLO; }

bool si_fm_nivel(int *dbm, int *snr)
{
	if (est != E_LISTO) return false;
	static const uint8_t c[2] = { 0x23, 0x00 };             /* FM_RSQ_STATUS */
	uint8_t r[8];
	if (!orden(c, 2, r, 8, 5)) return false;
	*dbm = (int)(int8_t)r[4] - 107;         /* dBµV en 50 Ω → dBm */
	*snr = r[5];
	return true;
}
