/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "baliza.h"
#include <string.h>
#include "aprs_fmt.h"
#include "gps.h"
#include "trama.h"
#include "bandas.h"

#define NUNCA 0x0FFFFFFFu
#define MINIMO_MS 10000u        /* nunca dos balizas automáticas más seguidas que esto */

/* Las mismas tablas que WAVE-X+ (aprs.c, sbp): km/h, segundos y grados */
typedef struct { uint16_t lento_s; uint8_t lento; uint16_t rapido_s; uint8_t rapido, min_s, giro; uint16_t pend; } sb_t;
static const sb_t sb[SB_CUSTOM] = {
	{ 1800, 5, 90, 100, 15, 30, 240 },
	{ 1800, 2, 180, 10, 30, 30, 60 },
	{ 1800, 4, 120, 30, 20, 25, 100 },
	{ 1800, 10, 90, 100, 15, 25, 240 },
	{ 1800, 2, 300, 25, 30, 20, 60 },
};
/* SmartBeaconing Custom: los 7 parámetros editables del FT5DE / WAVE-X+ (velocidad baja/alta km/h, ritmo lento min,
 * ritmo rápido s, ángulo de giro °, pendiente °·mph, tiempo de giro s), con los mismos límites y valores por defecto */
const uint8_t baliza_sbc_def[7] = { 5, 70, 30, 120, 28, 26, 30 };
const uint8_t baliza_sbc_min[7] = { 2, 6, 1, 10, 5, 1, 5 };
const uint8_t baliza_sbc_max[7] = { 30, 90, 100, 180, 90, 255, 180 };
/* la fila del perfil: fija para los presets, construida desde cfg.sbc para SB_CUSTOM (misma conversión que WAVE-X+) */
static sb_t sb_de(const bcn_cfg_t *c)
{
	const unsigned i = c->perfil < N_SB ? c->perfil : SB_NORMAL;
	if (i < SB_CUSTOM) return sb[i];
	const uint8_t *x = c->sbc; sb_t s;
	s.lento = x[0]; s.rapido = x[1] > x[0] ? x[1] : (uint8_t)(x[0] + 1);
	s.lento_s = (uint16_t)(x[2] * 60); s.rapido_s = x[3];
	s.min_s = x[6]; s.giro = x[4]; s.pend = (uint16_t)(x[5] * 10);
	return s;
}

/* ---- la hora ---- */
/* El oscilador interno se va hasta un 2,5 %: 25 ms por segundo sin GPS. Con GPS la hora se corrige cada segundo. */
uint32_t baliza_error_ms(void)
{
	if (!gps.tod_ok || gps.time_src != GPS_TIME_GPS) return 0xFFFFFFFFu;
	return gps.time_age_s >= 1000000u ? 0xFFFFFFFEu : gps.time_age_s * 25u;
}
int baliza_hora_vale(void) { return baliza_error_ms() <= 2000u; }       /* 80 s sin GPS */
static uint32_t segundo_del_dia(void) { return (uint32_t)gps.hour * 3600u + (uint32_t)gps.minute * 60u + gps.second; }

uint16_t baliza_intervalo(uint16_t s)
{
	if (s < 60) s = 60;
	if (s > 3600) s = 3600;
	for (uint16_t n = 0;; n++) {
		if (s + n <= 3600 && 3600 % (s + n) == 0) return (uint16_t)(s + n);
		if (s - n >= 60 && 3600 % (s - n) == 0) return (uint16_t)(s - n);
	}
}
uint16_t baliza_turno(const bcn_cfg_t *c)
{
	const uint16_t cada = baliza_intervalo(c->cada_s);
	if (c->turno_s != TURNO_AUTO) return (uint16_t)(c->turno_s % cada);
	uint32_t h = 2166136261u;       /* FNV-1a de "INDICATIVO-SSID": siempre el mismo, y repartido entre estaciones */
	for (const char *p = c->indicativo; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
	h = (h ^ (uint32_t)(c->ssid + 1)) * 16777619u;
	return (uint16_t)((h ^ h >> 16) % cada);
}
/* Número del turno en que estamos; a medianoche vuelve a empezar */
static int32_t turno_ahora(const baliza_t *b)
{
	const uint32_t cada = baliza_intervalo(b->cfg.cada_s), t = segundo_del_dia() + 86400u - baliza_turno(&b->cfg);
	return (int32_t)(t % 86400u / cada);
}

/* ---- cuándo ---- */
static uint32_t azar(baliza_t *b) { b->sorteo = b->sorteo * 1103515245u + 12345u; return b->sorteo >> 16; }
static uint32_t cada_fija(const bcn_cfg_t *c) { return c->cada_s < 60 ? 60 : c->cada_s > 3600 ? 3600 : c->cada_s; }
static void sortear(baliza_t *b)
{
	const uint32_t s = cada_fija(&b->cfg);
	b->objetivo_s = (uint16_t)(s - s * (azar(b) % 201u) / 1000u);
}
static uint32_t cada_smart(const baliza_t *b)   /* segundos; 0: por el giro, ya */
{
	const sb_t f = sb_de(&b->cfg);
	const uint32_t v = b->cfg.a_mano ? 0 : gps.speed_kmh10 / 10u;
	uint32_t s = v <= f.lento ? f.lento_s : v >= f.rapido ? f.rapido_s : (uint32_t)f.rapido_s * f.rapido / v;
	if (s > f.lento_s) s = f.lento_s;
	if (v > f.lento && b->primera && b->desde_ms >= f.min_s * 1000u) {
		int g = (int)gps.course10 - (int)b->rumbo10;
		if (g < 0) g = -g;
		if (g > 1800) g = 3600 - g;
		/* la pendiente es en grados por mph; en décimas de grado y décimas de km/h, para no redondear la velocidad de a pie */
		if (g >= f.giro * 10 + (int)(f.pend * 161u / gps.speed_kmh10)) return 0;
	}
	return s;
}

void baliza_inicio(baliza_t *b, const bcn_cfg_t *cfg, uint32_t semilla)
{
	memset(b, 0, sizeof *b);
	b->cfg = *cfg;
	b->desde_ms = NUNCA;
	b->sorteo = semilla;
	b->turno_hecho = -1;
	sortear(b);
}
void baliza_config(baliza_t *b, const bcn_cfg_t *cfg)
{
	const uint8_t antes = b->cfg.modo;
	b->cfg = *cfg;
	b->turno_hecho = -1;
	if (antes == BCN_OFF && cfg->modo) b->primera = 0;      /* al encenderla, sale la primera */
	sortear(b);
}
bcn_espera_t baliza_espera_mano(const baliza_t *b, int abierta)
{
	if (!b->cfg.indicativo[0]) return BCN_SIN_INDICATIVO;
	if (!b->cfg.a_mano && !gps.fix) return BCN_SIN_GPS;
	return abierta ? BCN_LISTA : BCN_TX_CERRADA;
}
bcn_espera_t baliza_espera(const baliza_t *b, int tx_abierta)
{
	const bcn_cfg_t *c = &b->cfg;
	if (!c->modo || c->modo >= N_BCN) return BCN_APAGADA;
	if (!c->indicativo[0]) return BCN_SIN_INDICATIVO;
	if (!c->a_mano) {
		if (!gps.fix) return BCN_SIN_GPS;       /* nunca con una posición vieja */
		if (!gps_good()) return BCN_MAL_FIX;
	}
	if (c->modo == BCN_TURNO && !baliza_hora_vale()) return BCN_SIN_HORA;
	return tx_abierta ? BCN_LISTA : BCN_TX_CERRADA;
}
const char *baliza_motivo(bcn_espera_t e)
{
	static const char *const t[] = { "", "OFF", "NO CALLSIGN", "WAIT GPS", "POOR FIX", "NO GPS TIME", "TX LOCKED" };
	return (unsigned)e < sizeof t / sizeof t[0] ? t[e] : "";
}
uint32_t baliza_falta_s(const baliza_t *b)
{
	const uint32_t s = b->desde_ms / 1000u;
	if (b->cfg.modo == BCN_TURNO) {
		const uint32_t cada = baliza_intervalo(b->cfg.cada_s);
		return cada - (segundo_del_dia() + 86400u - baliza_turno(&b->cfg)) % cada;
	}
	const uint32_t cada = b->cfg.modo == BCN_SMART ? cada_smart(b) : b->objetivo_s;
	return !b->primera || s >= cada ? 0 : cada - s;
}
int baliza_tic(baliza_t *b, uint32_t ms, int tx_abierta)
{
	b->desde_ms = b->desde_ms < NUNCA - ms ? b->desde_ms + ms : NUNCA;
	if (baliza_espera(b, tx_abierta) != BCN_LISTA) {
		b->reintento_ms = 0;
		b->turno_hecho = -1;            /* al volver la hora, el turno en curso no se da por perdido ni se repite: se espera al siguiente */
		return 0;
	}
	if (b->reintento_ms) {
		if (b->reintento_ms > ms) { b->reintento_ms = (uint16_t)(b->reintento_ms - ms); return 0; }
		b->reintento_ms = 0;
		return 1;
	}
	if (b->desde_ms < MINIMO_MS) return 0;
	if (b->cfg.modo == BCN_TURNO) {
		const int32_t t = turno_ahora(b);
		if (b->turno_hecho < 0) { b->turno_hecho = t; return 0; }      /* recién llegados: a esperar el nuestro */
		const int32_t dia = 86400 / baliza_intervalo(b->cfg.cada_s), pasa = (t - b->turno_hecho + dia) % dia;
		if (!pasa || pasa > dia / 2) return 0;  /* el mismo, o el GPS ha atrasado el reloj: ese turno ya se dio */
		b->turno_hecho = t;
		return 1;
	}
	if (!b->primera) return 1;              /* la primera posición buena tras encender sale en el momento */
	return b->desde_ms / 1000u >= (b->cfg.modo == BCN_SMART ? cada_smart(b) : b->objetivo_s);
}
void baliza_hecha(baliza_t *b)
{
	b->desde_ms = 0; b->primera = 1; b->reintento_ms = 0;
	b->rumbo10 = gps.course10;
	b->enviadas++;
	if (gps.tod_ok) { b->ult_h = gps.hour; b->ult_m = gps.minute; b->ult_s = gps.second; b->ult_hay = 1; }
	sortear(b);
}
void baliza_ocupado(baliza_t *b) { b->reintento_ms = 5000; }

/* ---- la trama ---- */
int baliza_trama(const baliza_t *b, uint8_t *out, int max)
{
	const bcn_cfg_t *c = &b->cfg;
	char info[128], destino[8] = TOCALL;
	aprs_pos_t p;
	if (!c->indicativo[0] || max < 10 * 7 + 2 + (int)sizeof info) return 0;
	memset(&p, 0, sizeof p);
	p.speed = p.course = -1; p.alt = APRS_NOALT;
	if (c->a_mano) { p.lat = c->lat_e5; p.lon = c->lon_e5; }
	else {
		if (!gps.fix || !gps_best(&p.lat, &p.lon)) return 0;    /* parado, la posición promediada */
		const int v = gps.speed_kmh10 / 10;
		if (v >= 3) { p.speed = v; if (gps.hdg_conf) p.course = (gps.hdg10 + 5) / 10 % 360; }
		if (c->altitud && gps.alt_ok) p.alt = gps.alt_dm / 10;
	}
	if (c->sim_t && c->sim_c) { p.sym_t = c->sim_t; p.sym_c = c->sim_c; } else aprs_sym_for_ssid(c->ssid, &p.sym_t, &p.sym_c);
	p.msg_cap = 1; p.amb = c->amb; p.dao = c->dao && !c->amb; p.mice = MICE_M0;
	p.comment = c->comentario;
	int n = aprs_info_pos(&p, c->formato < FMT_N ? c->formato : FMT_PLAIN, info, (int)sizeof info - 8, destino);
	if (n <= 0) return 0;
	if (c->hora && baliza_hora_vale() && (info[0] == '=' || info[0] == '!')) {
		memmove(info + 8, info + 1, (size_t)(n - 1));
		info[0] = info[0] == '=' ? '@' : '/';
		const uint8_t t[3] = { gps.hour, gps.minute, gps.second };
		for (int i = 0; i < 3; i++) { info[1 + 2 * i] = (char)('0' + t[i] / 10); info[2 + 2 * i] = (char)('0' + t[i] % 10); }
		info[7] = 'h';
		n += 7;
	}
	return trama_arma(c->indicativo, c->ssid, c->ruta, destino, info, n, out, max);
}

uint16_t baliza_va_ctcss10(const bcn_cfg_t *c)
{
	switch (bandas_region_ahora()) {
	case 2: return BALIZA_VA_R2_TONO10;
	case 3: return c->va_r3_tono10 ? c->va_r3_tono10 : BALIZA_VA_R1_TONO10;
	default: return BALIZA_VA_R1_TONO10;
	}
}

uint16_t baliza_va_tono10(const baliza_t *b)
{
	return b->cfg.voice_alert ? baliza_va_ctcss10(&b->cfg) : 0;
}
