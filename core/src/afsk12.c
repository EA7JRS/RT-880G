/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "afsk12.h"
#include <string.h>
#include "afsk.h"
#include "ax25.h"
#include "afsk12_tab.h"
extern int ax25_fix_bits;

#define NDEC 7                  /* decisores: el 0, cada tono contra su pico y su valle; del 1 al 6, el espacio pesado */
#define MAXBITS 1536            /* de trama en crudo que guarda cada decisor: unos 245 bytes; las más largas, por ax25.c */
#define PEORES 12               /* bits poco fiables que se prueban cambiados */
#define APUNTA (PEORES + 8)     /* y los que se van apuntando: los ocho últimos son de la bandera y no cuentan */
#define MAX_BYTES 3             /* cuántos se cambian a la vez, como mucho, en una trama de bytes enteros */
#define MAX_SUELTA 2             /* y en una que no lo es */
#define TRES_DE 8                /* de tres en tres, solo entre los ocho peores: 56 pruebas en vez de 220 */
#define ESPERAN 4               /* tramas que no cuadraron, a la cola */
#define PASO 429496730u         /* 2^32 / 10: un bit son diez muestras */
#define INERCIA 230             /* de 256: lo que queda del error del reloj en cada cambio de tono */
#define TOPE 20000              /* el audio, nivelado, no pasa de aquí */
#define GANA_MAX 64

afsk12_cuenta_t afsk12_cuenta;
static afsk12_fn da;
/* el espacio, pesado de 0,5 a 4 veces, de 1,516 en 1,516 (Q4) */
static const uint8_t peso[NDEC] = { 0, 8, 12, 18, 28, 42, 64 };

static int16_t ent[2 * A12_NB];         /* lo último que ha entrado, dos veces seguidas: el filtro lo lee de un tirón */
static int16_t mez[4][2 * A12_NL];      /* mezclas: 1200 en fase y en cuadratura, 2200 lo mismo */
static uint8_t ie, im, io;              /* por dónde van ent, mez y la tabla de los tonos */
static int32_t nivel;                   /* el pico reciente del audio */
static uint32_t amp[2];                 /* amplitud de cada tono */
static int32_t pico[2], valle[2];       /* y su pico y su valle, Q8 */
static uint32_t ahora, visto_en;         /* visto_en: la última vez que se vio que entraba una trama */
static uint16_t ult16; static uint8_t dentro, unos0;     /* del primer decisor: los últimos bits, si va por dentro de una trama */

typedef struct {
	int32_t reloj;
	uint8_t tono, sh;
	uint16_t n;                     /* bits guardados; el 0 es el último de la bandera anterior */
	uint8_t bits[MAXBITS / 8];
	uint16_t donde[APUNTA]; uint8_t cuanto[APUNTA], np;     /* los menos fiables, del peor al mejor */
} decisor_t;
static decisor_t dec[NDEC];
static struct {                         /* una trama que no cuadró: sus bits, los dudosos y por dónde van las pruebas */
	uint8_t bits[MAXBITS / 8];
	uint16_t fin, p[PEORES];
	uint8_t np, nc, i[3], max, hay;         /* nc: cuántos se cambian a la vez ahora; i[]: cuáles (índices de p[]) */
	uint8_t resuelta;                       /* con esos cuadra: espera a `listo` por si llega limpia la trama de la que es un trozo */
	uint32_t en, listo;
} cola[ESPERAN];
static ax25_rx_t fec_rx;                /* FX.25 e IL2P (y las tramas largas), con el primer decisor */
static uint8_t tr[AX25_MAX + 2];
static struct { uint16_t fcs, len; uint32_t en, margen; } vista[6];
static struct { uint32_t a, b; uint8_t hay; } hecha[3];        /* de qué muestra a qué muestra van las últimas tramas entregadas */

static uint32_t raiz(uint32_t v, uint32_t r)    /* r: la de la muestra anterior, que está cerca */
{
	if (!v) return 0;
	if (!r) { r = 1; while (r * r < v && r < 46340) r <<= 1; }
	r = (r + v / r) >> 1; r = (r + v / r) >> 1;
	return r ? (r + v / r) >> 1 : 0;
}
/* Los decisores cierran la misma trama con pocas muestras de diferencia: eso es lo que se descarta por repetido, y no
 * la misma trama emitida dos veces seguidas, que hay repetidores que lo hacen y son dos tramas. `en` es la muestra en
 * que se cerró. Un bloque de FX.25 acaba más tarde que el AX.25 que lleva dentro: hasta 255 bytes */
#define JUNTAS 64
#define JUNTAS_FX (255 * 80 + JUNTAS)
#define ESPERA (MAXBITS * 10)   /* lo que puede tardar en acabar una trama de la que ya se ha cerrado un trozo */
static int cerca(uint32_t a, uint32_t b, uint32_t margen) { return (uint32_t)(a - b + margen) <= 2 * margen; }
/* ¿se pisan (en más de 20 bits) lo que va de a1 a b1 y lo que va de a2 a b2? Todo, muestras de hace poco */
static int pisa(uint32_t a1, uint32_t b1, uint32_t a2, uint32_t b2)
{
	const int32_t x1 = (int32_t)(a1 - ahora), y1 = (int32_t)(b1 - ahora), x2 = (int32_t)(a2 - ahora), y2 = (int32_t)(b2 - ahora);
	return (y1 < y2 ? y1 : y2) - (x1 > x2 ? x1 : x2) > 200;
}
/* como: 0 limpia, 1 por confianza, 2 por FX.25 o IL2P. dura: las muestras que ocupó.
 * De un trozo de audio sale una trama y no más: lo que espere en la cola de ese mismo trozo (la misma trama por otro
 * decisor, o un pedazo suyo cortado por una bandera falsa, que al probarle bits podría cuadrar por casualidad) se tira */
static void entrega(const uint8_t *f, int len, int como, uint32_t en, uint32_t margen, uint32_t dura)
{
	const uint16_t c = ax25_fcs(f, len);
	const uint32_t desde = en - dura - (margen > JUNTAS ? margen : 0);
	for (int i = 0; i < ESPERAN; i++) if (cola[i].hay && pisa(cola[i].en - cola[i].fin * 10u, cola[i].en, desde, en + JUNTAS)) cola[i].hay = 0;
	for (int i = 0; i < 6; i++) if (vista[i].len == len && vista[i].fcs == c && cerca(vista[i].en, en, vista[i].margen > margen ? vista[i].margen : margen)) { afsk12_cuenta.repetidas++; return; }
	memmove(&vista[1], &vista[0], sizeof vista[0] * 5);
	vista[0].fcs = c; vista[0].len = (uint16_t)len; vista[0].en = en; vista[0].margen = margen;
	memmove(&hecha[1], &hecha[0], sizeof hecha[0] * 2);
	hecha[0].a = desde; hecha[0].b = en + JUNTAS; hecha[0].hay = 1;
	afsk12_cuenta.tramas++;
	if (como == 0) afsk12_cuenta.limpias++; else if (como == 1) afsk12_cuenta.por_confianza++; else afsk12_cuenta.por_fec++;
	if (da) da(f, len, como != 0);
}
static void de_ax25(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{
	(void)ctx;
	entrega(f, len, fixed || kind != RXK_AX25 ? 2 : 0, ahora, kind == RXK_FX25 ? JUNTAS_FX : JUNTAS, (uint32_t)(len + 2) * 80u);
}

#define BIT(b, i) ((b)[(i) >> 3] >> ((i) & 7) & 1)
/* Los bits [1, fin), con los de `cambia` al revés: NRZI, sin los ceros de relleno, a bytes. Devuelve el largo sin FCS
 * si cuadra; -1 si son bytes enteros pero el CRC no cuadra; 0 si no es una trama */
static int lee(const uint8_t *bits, int fin, const uint16_t *cambia, int nc)
{
	int unos = 0, nb = 0, by = 0, antes = BIT(bits, 0);
	uint8_t acc = 0;
	for (int i = 1; i < fin; i++) {
		int t = BIT(bits, i);
		for (int k = 0; k < nc; k++) if (cambia[k] == i) t ^= 1;
		const int uno = t == antes;
		antes = t;
		if (uno) { if (++unos > 5) return 0; }
		else { const int relleno = unos == 5; unos = 0; if (relleno) continue; }
		acc = (uint8_t)(acc >> 1 | (uno ? 0x80 : 0));
		if (++nb == 8) { nb = 0; if (by >= (int)sizeof tr) return 0; tr[by++] = acc; }
	}
	if (nb || by < 17 + 2) return 0;
	const uint16_t f = ax25_fcs(tr, by - 2);
	return tr[by - 2] == (f & 255) && tr[by - 1] == (f >> 8) ? by - 2 : -1;
}
/* Una trama arreglada a ciegas solo vale si tiene pinta de APRS, con la misma vara que ax25.c: direcciones de letras y
 * cifras (los espacios, al final), UI sin protocolo, y texto ASCII sin caracteres de control. El CRC solo no basta: de
 * una trama con más errores de los que se arreglan salen hasta 134 pruebas por decisor, y una de cada 65 536 cuadra por
 * casualidad. Lo que se pierde: las tramas con letras de fuera del ASCII (UTF-8) solo entran si llegan limpias */
static int sana(const uint8_t *f, int n)
{
	int a = 0;
	while (a < n && a < 70 && !(f[a] & 1)) a++;
	if (a >= n || (a + 1) % 7 || a + 1 < 14 || a + 3 > n || f[a + 1] != 0x03 || f[a + 2] != 0xF0) return 0;
	for (int i = 0; i < a; i += 7) {
		int espacio = 0;
		for (int k = 0; k < 6; k++) {
			const int c = f[i + k] >> 1;
			if (f[i + k] & 1) return 0;
			if (c == ' ') { if (!k) return 0; espacio = 1; continue; }
			if (espacio || !((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return 0;
		}
	}
	for (int i = a + 3; i < n; i++) if ((f[i] < 0x1c && f[i] != '\r' && f[i] != '\n') || f[i] > 0x7f) return 0;
	return 1;
}
static void cierra(decisor_t *d)        /* acaba de llegar una bandera: lo que hay antes de ella, ¿es una trama? */
{
	const int fin = d->n - 8;
	if (fin - 1 < 19 * 8) return;
	const int len = lee(d->bits, fin, 0, 0);
	if (len > 0) { entrega(tr, len, 0, ahora, JUNTAS, (uint32_t)fin * 10u); return; }
	for (int i = 0; i < 3; i++) if (hecha[i].hay && pisa(ahora - (uint32_t)fin * 10u, ahora, hecha[i].a, hecha[i].b)) return;        /* de ese trozo ya salió una */
	/* No cuadra: a la cola, con sus bits dudosos. Si eran bytes enteros, los doce peores (se probarán de uno, de dos y
	 * de tres); si no (un error ha tocado un cero de relleno), los seis peores, de uno y de dos: el ruido solo da de
	 * estas, y así no cuesta */
	const int max = len < 0 ? PEORES : 6;
	int k = 0;
	while (k < ESPERAN && cola[k].hay) k++;
	if (k == ESPERAN && len < 0) for (k = 0; k < ESPERAN && (cola[k].max == MAX_BYTES || cola[k].resuelta); k++) { }   /* sin sitio: una de bytes enteros echa a una que no */
	if (k == ESPERAN) { afsk12_cuenta.sin_sitio++; return; }
	cola[k].np = 0;
	for (int i = 0; i < d->np && cola[k].np < max; i++) if (d->donde[i] < fin) cola[k].p[cola[k].np++] = d->donde[i];
	if (!cola[k].np) return;
	memcpy(cola[k].bits, d->bits, (size_t)(fin + 7) >> 3);
	cola[k].fin = (uint16_t)fin; cola[k].max = len < 0 ? MAX_BYTES : MAX_SUELTA; cola[k].nc = 1; cola[k].i[0] = 0; cola[k].en = ahora; cola[k].resuelta = 0;
	cola[k].hay = 1;
}
int afsk12_trabaja(int presupuesto)
{
	int queda = 0;
	for (int k = 0; k < ESPERAN; k++) {
		uint16_t c[3];
		uint8_t *const i = cola[k].i;
		if (cola[k].hay && cola[k].resuelta) {          /* ya cuadró: cuando pase el plazo sin que nadie la tire, sale */
			if ((int32_t)(ahora - cola[k].listo) < 0) continue;
			const int nc = cola[k].nc;
			for (int j = 0; j < nc; j++) c[j] = cola[k].p[i[j]];
			const int len = lee(cola[k].bits, cola[k].fin, c, nc);
			const uint32_t en = cola[k].en, dura = cola[k].fin * 10u;
			cola[k].hay = 0;
			if (len > 0) { afsk12_cuenta.de[nc - 1]++; entrega(tr, len, 1, en, JUNTAS, dura); }
			continue;
		}
		/* las pruebas: primero cada bit dudoso solo, luego de dos en dos y luego de tres en tres (lo más probable,
		 * primero); c[] son los que se cambian esta vez, de menor a mayor */
		while (cola[k].hay && presupuesto > 0) {
			const int nc = cola[k].nc, np = nc == 3 && cola[k].np > TRES_DE ? TRES_DE : cola[k].np;
			for (int j = 0; j < nc; j++) c[j] = cola[k].p[i[j]];
			afsk12_cuenta.intentos++; presupuesto -= cola[k].fin;
			const int len = lee(cola[k].bits, cola[k].fin, c, nc);
			if (len > 0 && sana(tr, len)) { cola[k].resuelta = 1; cola[k].listo = cola[k].en + ESPERA; break; }
			/* la combinación siguiente de nc entre np; agotadas, con uno más */
			int j = nc - 1;
			while (j >= 0 && i[j] == np - nc + j) j--;
			if (j >= 0) { i[j]++; for (int q = j + 1; q < nc; q++) i[q] = (uint8_t)(i[q - 1] + 1); continue; }
			if (nc >= cola[k].max || nc >= cola[k].np) { cola[k].hay = 0; break; }
			cola[k].nc = (uint8_t)(nc + 1);
			for (int q = 0; q <= nc; q++) i[q] = (uint8_t)q;
		}
		queda |= cola[k].hay && !cola[k].resuelta;
	}
	return queda;
}
static void bit(decisor_t *d, int tono, int fiable)     /* fiable: 0 nada, 255 del todo */
{
	if (d->n >= MAXBITS) { d->bits[0] = (uint8_t)BIT(d->bits, d->n - 1); d->n = 1; d->np = 0; d->sh = 0; }
	const int antes = d->n ? BIT(d->bits, d->n - 1) : 0;
	if (tono) d->bits[d->n >> 3] |= (uint8_t)(1 << (d->n & 7)); else d->bits[d->n >> 3] &= (uint8_t)~(1 << (d->n & 7));
	/* apunta el bit entre los menos fiables, en su sitio */
	int j = d->np < APUNTA ? d->np++ : APUNTA;
	if (j == APUNTA) { if (fiable >= d->cuanto[APUNTA - 1]) j = -1; else j = APUNTA - 1; }
	if (j >= 0) {
		while (j > 0 && d->cuanto[j - 1] > fiable) { d->cuanto[j] = d->cuanto[j - 1]; d->donde[j] = d->donde[j - 1]; j--; }
		d->cuanto[j] = (uint8_t)fiable; d->donde[j] = d->n;
	}
	d->n++;
	d->sh = (uint8_t)(d->sh >> 1 | (tono == antes ? 0x80 : 0));
	if (d == &dec[0]) {             /* ¿entra una trama? Dos banderas seguidas la abren (una sola la da el ruido cada dos por tres) y siete unos la cierran */
		ult16 = (uint16_t)(ult16 >> 1 | (tono == antes ? 0x8000 : 0));
		unos0 = tono == antes ? (uint8_t)(unos0 < 255 ? unos0 + 1 : 255) : 0;
		if (ult16 == 0x7E7E) dentro = 1; else if (unos0 >= 7) dentro = 0;
		if (dentro) visto_en = ahora;
	}
	if (d->sh != 0x7E) return;
	cierra(d);
	d->bits[0] = (uint8_t)tono; d->n = 1; d->np = 0;
}

void afsk12_inicio(afsk12_fn cb)
{
	da = cb;
	memset(ent, 0, sizeof ent); memset(mez, 0, sizeof mez); memset(dec, 0, sizeof dec); memset(vista, 0, sizeof vista); memset(cola, 0, sizeof cola); memset(hecha, 0, sizeof hecha);
	memset(&afsk12_cuenta, 0, sizeof afsk12_cuenta);
	ie = im = io = 0; pico[0] = pico[1] = valle[0] = valle[1] = 0; amp[0] = amp[1] = 0; nivel = TOPE / GANA_MAX; ahora = 0; visto_en = 0x80000000u; ult16 = 0; dentro = unos0 = 0;
	ax25_rx_init(&fec_rx, afsk_fec(), de_ax25, 0);
}
int afsk12_ocupado(void) { return ahora - visto_en < AFSK12_FS / 8; }

void afsk12_muestras(const int16_t *x, int n)
{
	for (int k = 0; k < n; k++, ahora++) {
		/* el audio, a un mismo nivel: sube con el pico en el acto y baja en un sexto de segundo, 64 veces como mucho */
		int32_t v = x[k];
		const int32_t a = v < 0 ? -v : v;
		if (a > nivel) nivel = a; else nivel -= (nivel >> 11) + 1;
		if (nivel < TOPE / GANA_MAX) nivel = TOPE / GANA_MAX;
		v = v * (TOPE * 256 / nivel) / 256;
		/* paso-banda */
		ent[ie] = ent[ie + A12_NB] = (int16_t)v;
		ie = (uint8_t)(ie + 1 == A12_NB ? 0 : ie + 1);
		const int16_t *e = &ent[ie];            /* del más viejo al más nuevo; el filtro es simétrico: se dobla */
		int32_t y = a12_banda[A12_NB / 2] * e[A12_NB / 2];
		for (int i = 0; i < A12_NB / 2; i++) y += a12_banda[i] * (e[i] + e[A12_NB - 1 - i]);
		y >>= 15;                               /* la mitad: cabe en 16 bits */
		/* cada tono, a cero, y el paso-bajo */
		mez[0][im] = mez[0][im + A12_NL] = (int16_t)(y * a12_cm[io] >> 14); mez[1][im] = mez[1][im + A12_NL] = (int16_t)(y * a12_sm[io] >> 14);
		mez[2][im] = mez[2][im + A12_NL] = (int16_t)(y * a12_cs[io] >> 14); mez[3][im] = mez[3][im + A12_NL] = (int16_t)(y * a12_ss[io] >> 14);
		io = (uint8_t)(io + 1 == 60 ? 0 : io + 1);
		im = (uint8_t)(im + 1 == A12_NL ? 0 : im + 1);
		int32_t s0 = 0, s1 = 0, s2 = 0, s3 = 0;
		const int16_t *m0 = &mez[0][im], *m1 = &mez[1][im], *m2 = &mez[2][im], *m3 = &mez[3][im];
		for (int i = 0; i < A12_NL; i++) { const int32_t h = a12_bajo[i]; s0 += h * m0[i]; s1 += h * m1[i]; s2 += h * m2[i]; s3 += h * m3[i]; }
		s0 >>= 15; s1 >>= 15; s2 >>= 15; s3 >>= 15;
		const uint32_t pot[2] = { (uint32_t)(s0 * s0 + s1 * s1), (uint32_t)(s2 * s2 + s3 * s3) };
		for (int t = 0; t < 2; t++) {
			amp[t] = raiz(pot[t], amp[t]);
			/* su pico y su valle: van deprisa hacia la señal y vuelven despacio */
			const int32_t q = (int32_t)(amp[t] << 8);
			pico[t] += q > pico[t] ? ((q - pico[t]) * 179) >> 8 : (q - pico[t]) >> 12;
			valle[t] += q < valle[t] ? ((q - valle[t]) * 179) >> 8 : ((q - valle[t]) + 4095) >> 12;
		}
		/* lo que dice cada decisor: positivo, marca (1200 Hz). Todo en 32 bits: las amplitudes no pasan de 15 */
		const int32_t rm = (pico[0] - valle[0]) >> 9, rs = (pico[1] - valle[1]) >> 9;
		const int32_t dm = (int32_t)amp[0] - ((pico[0] + valle[0]) >> 9), ds = (int32_t)amp[1] - ((pico[1] + valle[1]) >> 9);   /* lo que se aparta del medio */
		for (int i = 0; i < NDEC; i++) {
			decisor_t *d = &dec[i];
			int32_t o, total;
			if (i) { const int32_t pm = (int32_t)amp[0] << 4, ps = (int32_t)peso[i] * (int32_t)amp[1]; o = pm - ps; total = pm + ps; }
			else if (rm > 0 && rs > 0) { o = dm * rs - ds * rm; total = rm * rs; }         /* (dm / rm - ds / rs), entre -1 y 1 */
			else { o = 0; total = 1; }
			const int tono = o > 0;
			const int32_t antes = d->reloj;
			d->reloj = (int32_t)((uint32_t)d->reloj + PASO);
			if (tono != d->tono) { d->tono = (uint8_t)tono; d->reloj = (int32_t)(((int64_t)d->reloj * INERCIA) >> 8); }
			if (antes > 0 && d->reloj < 0) {        /* mitad del bit */
				uint32_t ao = (uint32_t)(o < 0 ? -o : o), tt = (uint32_t)total;
				while (ao >> 23) { ao >>= 1; tt >>= 1; }
				const uint32_t f = ao * 255u / (tt + 1);
				bit(d, tono, f > 255 ? 255 : (int)f);
				if (!i) {       /* FX.25, IL2P y las tramas largas. Sin el arreglo de AX.25 de ax25.c, que prueba todos los bits de la trama: aquí sobra, y de él salían dos de cada tres tramas falsas */
					const int su_arreglo = ax25_fix_bits;
					ax25_fix_bits = 0; ax25_rx_bit(&fec_rx, tono); ax25_fix_bits = su_arreglo;
				}
			}
		}
	}
}
