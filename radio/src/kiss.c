/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "kiss.h"

void kiss_saca(const uint8_t *f, int n, void (*pon)(uint8_t))
{
	pon(KISS_FEND); pon(0);
	for (int i = 0; i < n; i++) {
		if (f[i] == KISS_FEND) { pon(KISS_FESC); pon(KISS_TFEND); }
		else if (f[i] == KISS_FESC) { pon(KISS_FESC); pon(KISS_TFESC); }
		else pon(f[i]);
	}
	pon(KISS_FEND);
}
int kiss_byte(kiss_rx_t *k, uint8_t c)
{
	if (c == KISS_FEND) {
		const int n = k->dentro && !k->larga && !k->esc ? k->n : 0;    /* a medias de un escape, o larga de más: no vale */
		k->dentro = 1; k->n = 0; k->esc = 0; k->larga = 0;
		return n;
	}
	if (!k->dentro) return 0;               /* lo que llegue antes de la primera bandera no es de nadie */
	if (k->esc) {
		k->esc = 0;
		if (c == KISS_TFEND) c = KISS_FEND; else if (c == KISS_TFESC) c = KISS_FESC; else { k->larga = 1; return 0; }  /* escape mal hecho: trama perdida */
	} else if (c == KISS_FESC) { k->esc = 1; return 0; }
	if (k->n >= sizeof k->b) { k->larga = 1; return 0; }
	k->b[k->n++] = c;
	return 0;
}
void kiss_par_fabrica(kiss_par_t *p) { p->txdelay = 30; p->p = 63; p->slot = 10; p->cola = 10; p->duplex = 0; }
static bool ax25_bien(const uint8_t *f, int n)
{
	if (n < 16) return false;               /* dos direcciones, control y PID */
	for (int k = 0; k + 7 <= n && k < 10 * 7; k += 7) {
		for (int i = 0; i < 6; i++) { const uint8_t c = f[k + i]; if ((c & 1) || (c >> 1) < ' ' || (c >> 1) > 'Z') return false; }
		if (f[k + 6] & 1) return k >= 7 && k + 7 < n;    /* fin de las direcciones: al menos dos, y algo detrás */
	}
	return false;
}
kiss_que_t kiss_mira(kiss_par_t *p, const uint8_t *b, int n)
{
	if (n < 1) return KISS_NADA;
	if (b[0] == 0xFF) return KISS_ORDEN;    /* «salir de KISS»: aquí se sigue en KISS; se sale por el menú */
	if (b[0] >> 4) return KISS_MALA;        /* solo hay un puerto, el 0 */
	switch (b[0] & 15) {
	case 0: return ax25_bien(b + 1, n - 1) ? KISS_DATOS : KISS_MALA;
	case 1: if (n > 1) p->txdelay = b[1]; return KISS_ORDEN;
	case 2: if (n > 1) p->p = b[1]; return KISS_ORDEN;
	case 3: if (n > 1) p->slot = b[1]; return KISS_ORDEN;
	case 4: if (n > 1) p->cola = b[1]; return KISS_ORDEN;
	case 5: if (n > 1) p->duplex = b[1] != 0; return KISS_ORDEN;
	default: return KISS_ORDEN;             /* SetHardware y lo demás: se aceptan y no hacen nada */
	}
}
