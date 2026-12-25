/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "mensajes.h"
#include <string.h>
#include "ax25.h"

#define VENTANA_S 3600u         /* los envíos de un mismo mensaje caben en media hora larga */
#define GRUPO_S 1800u           /* un boletín se repite durante horas: la misma línea, una vez cada media hora */
#define ACUSE_S 60u             /* un acuse que no ha podido salir en un minuto ya no sirve: el otro lo volverá a pedir */
static const uint16_t espera_s[MSJ_ENVIOS] = { 30, 60, 120, 300, 900 };

static void copia(char *d, const char *s, unsigned max) { unsigned i = 0; for (; s[i] && i < max - 1; i++) d[i] = s[i]; d[i] = 0; }
static void mayus(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s = (char)(*s - 32); }
static int en_curso(const mensaje_t *m) { return m->estado == MSJ_ESPERA || m->estado == MSJ_ENVIADO; }

void msj_inicio(msj_t *t, uint32_t semilla) { memset(t, 0, sizeof *t); t->numero = (uint8_t)(semilla % 99u); }    /* no siempre desde 01: otros recuerdan los números de antes de apagar */

int msj_repasa(msj_t *t)
{
	if (t->n > N_MSJ || t->numero > 99) return 0;
	for (int i = 0; i < t->n; i++) {
		mensaje_t *m = &t->m[i];
		if (m->estado > MSJ_PARADO || !m->con[0] || !memchr(m->con, 0, sizeof m->con) || !memchr(m->autor, 0, sizeof m->autor)
		    || !memchr(m->texto, 0, sizeof m->texto) || !memchr(m->id, 0, sizeof m->id)) return 0;
		m->s = m->prox_s = 0; m->viejo = 1;
		if (en_curso(m)) m->estado = MSJ_SIN_ACUSE;
	}
	t->n_acuse = 0;
	return 1;
}
static uint16_t serie(msj_t *t) { if (!++t->serie || t->serie > 30000) t->serie = 1; return t->serie; }
static mensaje_t *nuevo(msj_t *t)       /* 0 si están todos por enviar: no se pierde uno nuestro sin avisar */
{
	if (t->n == N_MSJ) {
		int k = -1;
		for (int i = 0; i < N_MSJ && k < 0; i++) if (!en_curso(&t->m[i]) && t->m[i].leido) k = i;
		for (int i = 0; i < N_MSJ && k < 0; i++) if (!en_curso(&t->m[i])) k = i;
		if (k < 0) return 0;
		memmove(&t->m[k], &t->m[k + 1], sizeof t->m[0] * (size_t)(N_MSJ - 1 - k));
		t->n--;
	}
	mensaje_t *m = &t->m[t->n++];
	memset(m, 0, sizeof *m);
	m->serie = serie(t);
	return m;
}
static int es_mio(const char *a, const char *yo)        /* "EA7JRS" y "EA7JRS-0" son el mismo */
{
	const size_t n = strlen(yo);
	return n && !strncmp(a, yo, n) && (!a[n] || (!strchr(yo, '-') && !strcmp(a + n, "-0")));
}
static void contestado(msj_t *t, const char *de, const char *id, int rechazo)
{
	for (int i = 0; i < t->n; i++) {
		mensaje_t *m = &t->m[i];
		if ((m->estado != MSJ_ENVIADO && m->estado != MSJ_SIN_ACUSE && m->estado != MSJ_PARADO) || !m->envios || strcmp(m->con, de) || strcmp(m->id, id)) continue;
		m->estado = rechazo ? MSJ_RECHAZADO : MSJ_CONFIRMADO;
	}
}
int msj_recibe(msj_t *t, const char *yo, const aprs_pkt_t *p, uint32_t s, int h, int mi)
{
	if (p->type != AP_MSG && p->type != AP_ACK && p->type != AP_REJ && p->type != AP_BULLETIN) return 0;
	if (es_mio(p->src, yo)) return 0;
	mensaje_t *m;
	if (p->type == AP_BULLETIN || (p->type == AP_MSG && aprs_group_addr(p->to))) {
		for (int i = 0; i < t->n; i++) if (t->m[i].estado == MSJ_DE_GRUPO && s - t->m[i].s < GRUPO_S && !strcmp(t->m[i].autor, p->src)
		    && !strcmp(t->m[i].con, p->to) && !strcmp(t->m[i].texto, p->text)) return 0;
		if (!(m = nuevo(t))) return 0;
		copia(m->con, p->to, sizeof m->con); copia(m->autor, p->src, sizeof m->autor);
		m->estado = MSJ_DE_GRUPO;
	} else {
		if (!es_mio(p->to, yo)) return 0;
		if (p->type != AP_MSG) { contestado(t, p->src, p->id, p->type == AP_REJ); return 0; }
		if (p->ackid[0]) contestado(t, p->src, p->ackid, 0);
		if (p->id[0]) {
			int i = 0;
			while (i < t->n_acuse && (strcmp(t->acuse[i].a, p->src) || strcmp(t->acuse[i].id, p->id))) i++;
			if (i == 4) { memmove(&t->acuse[0], &t->acuse[1], sizeof t->acuse[0] * 3); i = 3; t->n_acuse = 3; }
			if (i == t->n_acuse) t->n_acuse++;
			copia(t->acuse[i].a, p->src, sizeof t->acuse[i].a); copia(t->acuse[i].id, p->id, sizeof t->acuse[i].id); t->acuse[i].s = s; t->acuse[i].serie = serie(t);
		}
		/* repetido: mismo número y mismo texto. Solo el número no basta, que quien reinicia su equipo vuelve a empezar por el 1 */
		for (int i = 0; i < t->n; i++) if (t->m[i].estado == MSJ_RECIBIDO && s - t->m[i].s < (p->id[0] ? VENTANA_S : 30u) && !strcmp(t->m[i].con, p->src)
		    && !strcmp(t->m[i].id, p->id) && !strcmp(t->m[i].texto, p->text)) return 0;
		if (!(m = nuevo(t))) return 0;
		copia(m->con, p->src, sizeof m->con);
		m->estado = MSJ_RECIBIDO;
	}
	copia(m->id, p->id, sizeof m->id); copia(m->texto, p->text, sizeof m->texto);
	m->s = s; m->h = (uint8_t)h; m->m = (uint8_t)mi;
	return 1;
}
int msj_texto_vale(const char *x)
{
	int n = 0;
	for (; x[n]; n++) if (n >= MSJ_LARGO || x[n] < 32 || x[n] > 126 || x[n] == '{' || x[n] == '|' || x[n] == '~') return 0;
	return n > 0;
}
static void numerar(msj_t *t, mensaje_t *m)
{
	t->numero = (uint8_t)(t->numero % 99 + 1);
	m->id[0] = (char)('0' + t->numero / 10); m->id[1] = (char)('0' + t->numero % 10); m->id[2] = 0;
}
int msj_destino_vale(const char *a, const char *yo)
{
	char call[10];
	int ssid;
	const int n = (int)strlen(a);
	if (n < 1 || n > 9) return 0;
	return aprs_group_addr(a) || (n >= 3 && ax25_parse_call(a, n, call, &ssid) && !es_mio(a, yo));
}
int msj_escribe(msj_t *t, const char *yo, const char *a, const char *x, uint32_t s, int h, int mi)
{
	char call[10], con[10];
	int ssid, n = (int)strlen(a);
	if (!yo[0] || n < 1 || n > 9 || !msj_texto_vale(x)) return 0;
	copia(con, a, sizeof con); mayus(con);
	const int grupo = aprs_group_addr(con);
	if (!grupo) {
		if (!ax25_parse_call(con, n, call, &ssid)) return 0;
		if (n > 2 && !strcmp(con + n - 2, "-0")) con[n - 2] = 0;
		if (es_mio(con, yo)) return 0;
	}
	mensaje_t *m = nuevo(t);
	if (!m) return 0;
	copia(m->con, con, sizeof m->con); copia(m->texto, x, sizeof m->texto);
	if (!grupo) numerar(t, m);
	m->estado = MSJ_ESPERA; m->leido = 1; m->s = m->prox_s = s; m->h = (uint8_t)h; m->m = (uint8_t)mi;
	return 1;
}
void msj_para(msj_t *t, int i) { if (i >= 0 && i < t->n && en_curso(&t->m[i])) t->m[i].estado = MSJ_PARADO; }
int msj_otra_vez(msj_t *t, int i, uint32_t s)
{
	if (i < 0 || i >= t->n) return 0;
	mensaje_t *m = &t->m[i];
	if (m->estado != MSJ_SIN_ACUSE && m->estado != MSJ_PARADO && m->estado != MSJ_RECHAZADO) return 0;
	if (m->id[0]) numerar(t, m);
	m->estado = MSJ_ESPERA; m->envios = 0; m->prox_s = s; m->viejo = 0; m->s = s;
	return 1;
}
void msj_borra(msj_t *t, const char *con)
{
	int k = 0;
	for (int i = 0; i < t->n; i++) if (strcmp(t->m[i].con, con)) { if (k != i) t->m[k] = t->m[i]; k++; }
	t->n = (uint8_t)k;
}
void msj_leido(msj_t *t, const char *con) { for (int i = 0; i < t->n; i++) if (!strcmp(t->m[i].con, con)) t->m[i].leido = 1; }
int msj_sin_leer(const msj_t *t, const char *con)
{
	int n = 0;
	for (int i = 0; i < t->n; i++) if (!t->m[i].leido && (!con || !strcmp(t->m[i].con, con))) n++;
	return n;
}
int msj_charlas(const msj_t *t, uint8_t ix[N_MSJ])
{
	int n = 0;
	for (int i = t->n - 1; i >= 0; i--) {
		int k = 0;
		while (k < n && strcmp(t->m[ix[k]].con, t->m[i].con)) k++;
		if (k == n) ix[n++] = (uint8_t)i;
	}
	return n;
}
void msj_tic(msj_t *t, uint32_t s)
{
	for (int i = 0; i < t->n; i++) if (t->m[i].estado == MSJ_ENVIADO && t->m[i].envios >= MSJ_ENVIOS && (int32_t)(s - t->m[i].prox_s) >= 0) t->m[i].estado = MSJ_SIN_ACUSE;
	while (t->n_acuse && s - t->acuse[0].s > ACUSE_S) { memmove(&t->acuse[0], &t->acuse[1], sizeof t->acuse[0] * 3); t->n_acuse--; }
}
int msj_sale(const msj_t *t, uint32_t s, char *info, int max, int *que)
{
	for (int i = 0; i < t->n_acuse; i++) if (s - t->acuse[i].s <= ACUSE_S) { *que = t->acuse[i].serie; return aprs_info_ack(t->acuse[i].a, t->acuse[i].id, 0, info, max); }
	for (int i = 0; i < t->n; i++) {
		const mensaje_t *m = &t->m[i];
		if (!en_curso(m) || m->envios >= MSJ_ENVIOS || (int32_t)(s - m->prox_s) < 0) continue;
		*que = m->serie;
		return aprs_info_msg(m->con, m->texto, m->id, info, max);
	}
	return 0;
}
void msj_hecho(msj_t *t, int q, uint32_t s)
{
	for (int i = 0; i < t->n_acuse; i++) if (t->acuse[i].serie == q) {
		memmove(&t->acuse[i], &t->acuse[i + 1], sizeof t->acuse[0] * (size_t)(3 - i));
		t->n_acuse--;
		return;
	}
	int k = 0;
	while (k < t->n && t->m[k].serie != q) k++;
	if (k == t->n || !en_curso(&t->m[k])) return;
	mensaje_t *m = &t->m[k];
	if (!m->id[0]) { m->estado = MSJ_A_GRUPO; m->envios = 1; return; }
	m->prox_s = s + espera_s[m->envios];
	m->envios++;
	m->estado = MSJ_ENVIADO;
}
