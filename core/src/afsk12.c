/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
#include "afsk12.h"
#include <string.h>
#include "ax25.h"
#include "il2p.h"
#include "afsk12_tab.h"
extern int ax25_fix_bits;

#define NDEC 7                  /* decisores: el 0, cada tono contra su pico y su valle; del 1 al 6, el espacio pesado */
#define MAXBITS 1536            /* de trama en crudo que guarda cada decisor: unos 245 bytes; las más largas, por ax25.c */
#define PEORES 12               /* bits poco fiables que se prueban cambiados */
#define APUNTA (PEORES + 8)     /* y los que se van apuntando: los ocho últimos son de la bandera y no cuentan */
#define MAX_BYTES 3             /* cuántos se cambian a la vez, como mucho, en una trama de bytes enteros */
#define MAX_SUELTA 2             /* y en una que no lo es */
#define TRES_DE 8                /* de tres en tres, solo entre los ocho peores: 56 pruebas en vez de 220 */
#define CUESTA_IL 8             /* lo que cuesta probar un bit de IL2P, en bits de AX.25: hay que rehacer el Reed-Solomon */
#define ESPERAN 4               /* tramas que no cuadraron, a la cola */
#define PASO 429496730u         /* 2^32 / 10: un bit son diez muestras */
#define INERCIA 230             /* de 256: lo que queda del error del reloj en cada cambio de tono */
#define KI 13                   /* lo que cada cambio de tono corrige el paso del reloj (2^-13 de su error): con esto aguanta un
                                 * reloj un 2,5 % fuera, que es lo que da el oscilador de la radio, y cuesta un 0,5 % de tramas con ruido */
#define OLVIDO 8                /* y lo que se olvida esa corrección en cada cambio (2^-8): el ruido también empuja */
#define PASO5 858993459u        /* 2^32 / 5: en FSK, cinco muestras por bit */
#define INERCIA5 5              /* y en FSK, que tiene más cambios: cada cruce corrige 2^-5 del error */
#define KI5 12                  /* como KI y OLVIDO: con estos aguanta un reloj un 1,5 % fuera (un 2 %, casi siempre) */
#define OLVIDO5 8
#define NDEC5 3                 /* decisores en FSK: con cinco o siete no sale más */
#define TOPE 20000              /* el audio, nivelado, no pasa de aquí */
#define GANA_MAX 64

afsk12_cuenta_t afsk12_cuenta;
static afsk12_fn da;
/* el espacio, pesado de 0,5 a 4 veces, de 1,516 en 1,516 (Q4) */
static const uint8_t peso[NDEC] = { 0, 8, 12, 18, 28, 42, 64 };
/* en FSK, cada decisor corta a una altura: en medio, y un poco a cada lado (un dieciseisavo de la media amplitud: con
 * el doble o la mitad sale menos). Los bits que caen cerca del corte, que son los dudosos, los leen distinto */
static const int8_t desv[NDEC5] = { 0, -1, 1 };
/* G3RUH: en FSK los bits van revueltos (cada uno, con los de 12 y 17 antes) y hay que guardar 17 de antes de la trama.
 * spb: muestras por bit. pre: bits de antes de la trama que se guardan (el último de la bandera y, en G3RUH, 17 más) */
static uint8_t g3, spb = 10, pre, ndec = NDEC;
static uint32_t dl0;                    /* G3RUH: los últimos bits del primer decisor, para ax25.c */

static int16_t ent[2 * A12_NB];         /* lo último que ha entrado, dos veces seguidas: el filtro lo lee de un tirón */
static int16_t mez[4][2 * A12_NL];      /* mezclas: 1200 en fase y en cuadratura, 2200 lo mismo */
static uint8_t ie, im, io;              /* por dónde van ent, mez y la tabla de los tonos */
static int32_t nivel_au;                /* el pico reciente del audio */
static uint32_t amp[2];                 /* amplitud de cada tono */
static int32_t pico[2], valle[2];       /* y su pico y su valle, Q8 */
static uint32_t ahora, visto_en;         /* visto_en: la última vez que se vio que entraba una trama */
static uint16_t ult16; static uint8_t dentro, unos0;     /* del primer decisor: los últimos bits, si va por dentro de una trama */

typedef struct {
	int32_t reloj, u, frec;         /* en FSK: u, la muestra anterior, ya contra su altura; frec, lo que se adelanta o se atrasa el reloj */
	uint8_t tono, sh, lv;           /* lv: el último nivel (en G3RUH, ya sin revolver) */
	uint16_t n;                     /* bits guardados; el 0 es el último de la bandera anterior */
	uint8_t bits[MAXBITS / 8];
	uint16_t donde[APUNTA]; uint8_t cuanto[APUNTA], np;     /* los menos fiables, del peor al mejor */
	/* IL2P: no lleva banderas, sino una palabra de sincronía, una cabecera que dice lo que mide y el cuerpo */
	uint32_t il_acc;                /* los últimos 24 bits */
	uint16_t il_fin;                /* en la cabecera, los bits que van; en el cuerpo, los que tiene (con el CRC) */
	uint8_t il, il_inv, il_hfix;    /* il: 0 buscando la sincronía, 1 en la cabecera, 2 en el cuerpo (y entonces bits[] es suyo) */
	uint8_t il_hdr[IL2P_HDR_ALL];   /* la cabecera: como llega y, una vez leída, limpia */
} decisor_t;
static decisor_t dec[NDEC];
static struct {                         /* una trama que no cuadró: sus bits, los dudosos y por dónde van las pruebas */
	uint8_t bits[MAXBITS / 8];
	uint16_t fin, p[PEORES];
	uint8_t np, nc, i[3], max, hay, importa; /* nc: cuántos se cambian a la vez ahora; i[]: cuáles (índices de p[]) */
	uint8_t resuelta;                       /* con esos cuadra: espera a `listo` por si llega limpia la trama de la que es un trozo */
	uint8_t il, inv, hfix, hdr[IL2P_HDR];   /* il: es el cuerpo de una trama IL2P, con esta cabecera */
	uint32_t en, listo;
} cola[ESPERAN];
static ax25_fec_t fec_mem;
static ax25_rx_t fec_rx;                /* FX.25 e IL2P (y las tramas largas), con el primer decisor */
static uint8_t tr[AX25_MAX + 2];
static struct { uint16_t fcs, len : 10, forma : 2, como : 2; uint32_t en, margen; } vista[6];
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
#define JUNTAS_FX (255u * 8 * spb + JUNTAS)
#define ESPERA ((uint32_t)MAXBITS * spb)        /* lo que puede tardar en acabar una trama de la que ya se ha cerrado un trozo */
static int cerca(uint32_t a, uint32_t b, uint32_t margen) { return (uint32_t)(a - b + margen) <= 2 * margen; }
/* ¿se pisan (en más de 20 bits) lo que va de a1 a b1 y lo que va de a2 a b2? Todo, muestras de hace poco */
static int pisa(uint32_t a1, uint32_t b1, uint32_t a2, uint32_t b2)
{
	const int32_t x1 = (int32_t)(a1 - ahora), y1 = (int32_t)(b1 - ahora), x2 = (int32_t)(a2 - ahora), y2 = (int32_t)(b2 - ahora);
	return (y1 < y2 ? y1 : y2) - (x1 > x2 ? x1 : x2) > 20 * spb;
}
/* como: 0 limpia, 1 por confianza, 2 arreglada por el Reed-Solomon de FX.25 o de IL2P. dura: las muestras que ocupó.
 * De un trozo de audio sale una trama y no más: lo que espere en la cola de ese mismo trozo (la misma trama por otro
 * decisor, o un pedazo suyo cortado por una bandera falsa, que al probarle bits podría cuadrar por casualidad) se tira */
static void entrega(const uint8_t *f, int len, int forma, int como, uint32_t en, uint32_t margen, uint32_t dura)
{
	const uint16_t c = ax25_fcs(f, len);
	const uint32_t desde = en - dura - (margen > JUNTAS ? margen : 0);
	for (int i = 0; i < ESPERAN; i++) if (cola[i].hay && pisa(cola[i].en - (uint32_t)cola[i].fin * spb, cola[i].en, desde, en + JUNTAS)) cola[i].hay = 0;
	for (int i = 0; i < 6; i++) if (vista[i].len == len && vista[i].fcs == c && cerca(vista[i].en, en, vista[i].margen > margen ? vista[i].margen : margen)) { afsk12_cuenta.repetidas++; if (forma == RXK_FX25) vista[i].forma = RXK_FX25; return; }
	memmove(&vista[1], &vista[0], sizeof vista[0] * 5);
	vista[0].fcs = c; vista[0].len = (uint16_t)(len & 1023); vista[0].en = en; vista[0].margen = margen; vista[0].forma = (uint16_t)(forma & 3); vista[0].como = (uint16_t)(como & 3);
	memmove(&hecha[1], &hecha[0], sizeof hecha[0] * 2);
	hecha[0].a = desde; hecha[0].b = en + JUNTAS; hecha[0].hay = 1;
	afsk12_cuenta.tramas++;
	if (como == 0) afsk12_cuenta.limpias++; else if (como == 1) afsk12_cuenta.por_confianza++; else afsk12_cuenta.por_fec++;
	if (da) da(f, len, como != 0);
}
int afsk12_forma(uint16_t fcs, int len, int *como)
{
	for (int i = 0; i < 6; i++) if (vista[i].len && vista[i].len == len && vista[i].fcs == fcs) { *como = vista[i].como; return vista[i].forma; }
	return -1;
}
static void de_ax25(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{
	(void)ctx;
	entrega(f, len, kind, fixed ? 2 : 0, ahora, kind == RXK_FX25 ? JUNTAS_FX : JUNTAS, (uint32_t)(len + 2) * 8 * spb);
}

#define BIT(b, i) ((b)[(i) >> 3] >> ((i) & 7) & 1)
static void cambia(uint8_t *bits, const uint16_t *c, int nc) { for (int k = 0; k < nc; k++) bits[c[k] >> 3] ^= (uint8_t)(1 << (c[k] & 7)); }
/* el nivel de la línea en el bit i: en AFSK, el tono; en G3RUH, el bit sin revolver (de `pre` en adelante) */
static int nivel(const uint8_t *b, int i) { return g3 ? BIT(b, i) ^ BIT(b, i - 12) ^ BIT(b, i - 17) : BIT(b, i); }
/* Los bits (pre, fin): NRZI, sin los ceros de relleno, a bytes. Devuelve el largo sin FCS si cuadra; -1 si son bytes
 * enteros pero el CRC no cuadra; 0 si no es una trama */
static int lee(const uint8_t *bits, int fin)
{
	int unos = 0, nb = 0, by = 0, antes = 0;
	uint32_t h = 0;                 /* los bits de antes, para deshacer el revuelto de G3RUH: el más nuevo, abajo */
	uint8_t acc = 0;
	for (int i = 0; i < pre; i++) h = h << 1 | (uint32_t)BIT(bits, i);
	for (int i = pre; i < fin; i++) {
		const uint32_t b = BIT(bits, i);
		const int t = (int)(g3 ? (b ^ h >> 11 ^ h >> 16) & 1 : b), uno = t == antes;
		h = h << 1 | b; antes = t;
		if (i == pre) continue;         /* el último de la bandera: de él solo hace falta el nivel */
		if (uno) { if (++unos > 5) return 0; }
		else { const int relleno = unos == 5; unos = 0; if (relleno) continue; }
		acc = (uint8_t)(acc >> 1 | (uno ? 0x80 : 0));
		if (++nb == 8) { nb = 0; if (by >= (int)sizeof tr) return 0; tr[by++] = acc; }
	}
	if (nb || by < 17 + 2) return 0;
	const uint16_t f = ax25_fcs(tr, by - 2);
	return tr[by - 2] == (f & 255) && tr[by - 1] == (f >> 8) ? by - 2 : -1;
}
static int il_arreglos;          /* los bytes que arregló el Reed-Solomon en la última */
static int lee_il(const uint8_t *bits, int fin, const uint8_t *hdr, int inv, int hfix, int con_crc)
{
	static const uint8_t ham[16] = { 0x00, 0x71, 0x62, 0x13, 0x54, 0x25, 0x36, 0x47, 0x38, 0x49, 0x5A, 0x2B, 0x6C, 0x1D, 0x0E, 0x7F };  /* Hamming (7,4), el de IL2P+CRC */
	static uint8_t enc[MAXBITS / 8];
	uint8_t crc[IL2P_CRC];
	const int nby = fin >> 3;
	for (int i = 0; i < fin; i++) {
		enc[i >> 3] = (uint8_t)(enc[i >> 3] << 1 | (BIT(bits, i) ^ inv));
	}
	memcpy(crc, enc + nby - IL2P_CRC, IL2P_CRC);
	int fixed = hfix;
	const int len = il2p_decode(hdr, enc, crc, tr, (int)sizeof tr, &fixed);
	il_arreglos = fixed;
	if (len < 15 || !con_crc) return len < 15 ? 0 : len;
	const uint16_t f = ax25_fcs(tr, len);
	for (int k = 0; k < IL2P_CRC; k++) {
		const uint8_t x = (uint8_t)((crc[k] ^ ham[f >> (12 - 4 * k) & 15]) & 0x7F);
		if (x & (x - 1)) return 0;      /* más de un bit distinto: ese no es su CRC */
	}
	return len;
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
/* Una trama que no cuadra, a la cola, con sus bits dudosos (los `de` peores, para probarlos de `max` en `max`).
 * importa: no cede su sitio, y si no lo hay se lo quita a una que sí */
static int encola(const decisor_t *d, int fin, int de, int max, int importa)
{
	for (int i = 0; i < 3; i++) if (hecha[i].hay && pisa(ahora - (uint32_t)(fin - pre) * spb, ahora, hecha[i].a, hecha[i].b)) return -1;       /* de ese trozo ya salió una */
	int k = 0;
	while (k < ESPERAN && cola[k].hay) k++;
	if (k == ESPERAN && importa) for (k = 0; k < ESPERAN && (cola[k].importa || cola[k].resuelta); k++) { }
	if (k == ESPERAN) { afsk12_cuenta.sin_sitio++; return -1; }
	cola[k].hay = 0; cola[k].np = 0;
	for (int i = 0; i < d->np && cola[k].np < de; i++) if (d->donde[i] < fin) cola[k].p[cola[k].np++] = d->donde[i];
	if (!cola[k].np) return -1;
	memcpy(cola[k].bits, d->bits, (size_t)(fin + 7) >> 3);
	cola[k].fin = (uint16_t)fin; cola[k].max = (uint8_t)max; cola[k].importa = (uint8_t)importa; cola[k].nc = 1; cola[k].i[0] = 0; cola[k].en = ahora;
	cola[k].resuelta = 0; cola[k].il = 0;
	cola[k].hay = 1;
	return k;
}
static void cierra(decisor_t *d)        /* acaba de llegar una bandera: lo que hay antes de ella, ¿es una trama? */
{
	const int fin = d->n - 8;
	if (fin - pre - 1 < 19 * 8) return;
	const int len = lee(d->bits, fin);
	if (len > 0) { entrega(tr, len, RXK_AX25, 0, ahora, JUNTAS, (uint32_t)(fin - pre) * spb); return; }
	/* No cuadra. Si eran bytes enteros, los doce peores (se probarán de uno, de dos y de tres); si no (un error ha
	 * tocado un cero de relleno), los seis peores, de uno y de dos: el ruido solo da de estas, y así no cuesta */
	(void)encola(d, fin, len < 0 ? PEORES : 6, len < 0 ? MAX_BYTES : MAX_SUELTA, len < 0);
}
static void cierra_il(decisor_t *d)     /* ya está entero el cuerpo de una trama IL2P */
{
	const int fin = d->il_fin;
	const int len = lee_il(d->bits, fin, d->il_hdr, d->il_inv, d->il_hfix, 0);
	if (len > 0) entrega(tr, len, RXK_IL2P, il_arreglos ? 2 : 0, ahora, JUNTAS, (uint32_t)(fin + (IL2P_HDR_ALL + 3) * 8) * spb);
	else {                          /* los bloques tienen más errores de los que arregla su Reed-Solomon: a probar los dudosos */
		const int k = encola(d, fin, PEORES, MAX_BYTES, 1);
		if (k >= 0) { cola[k].il = 1; cola[k].inv = d->il_inv; cola[k].hfix = d->il_hfix; memcpy(cola[k].hdr, d->il_hdr, IL2P_HDR); }
	}
	d->il = 0; d->n = 0; d->np = 0; d->sh = 0;
}
/* una prueba de la trama k de la cola, con los bits c[] cambiados: su largo si cuadra y tiene pinta de APRS */
static int prueba(int k, const uint16_t *c, int nc)
{
	cambia(cola[k].bits, c, nc);
	const int len = cola[k].il ? lee_il(cola[k].bits, cola[k].fin, cola[k].hdr, cola[k].inv, cola[k].hfix, 1) : lee(cola[k].bits, cola[k].fin);
	cambia(cola[k].bits, c, nc);
	return len > 0 && sana(tr, len) ? len : 0;
}
int afsk12_trabaja(int presupuesto)
{
	int queda = 0;
	/* primero, las que importan (bytes enteros, o IL2P): las otras son casi siempre ruido */
	for (int vuelta = 0; vuelta < 2; vuelta++) for (int k = 0; k < ESPERAN; k++) {
		uint16_t c[3];
		uint8_t *const i = cola[k].i;
		if (!cola[k].hay || cola[k].importa == vuelta) continue;
		if (cola[k].resuelta) {         /* ya cuadró: cuando pase el plazo sin que nadie la tire, sale */
			if ((int32_t)(ahora - cola[k].listo) < 0) continue;
			const int nc = cola[k].nc;
			for (int j = 0; j < nc; j++) c[j] = cola[k].p[i[j]];
			const int len = prueba(k, c, nc);
			const int forma = cola[k].il ? RXK_IL2P : RXK_AX25;
			const uint32_t en = cola[k].en, dura = (uint32_t)cola[k].fin * spb;
			cola[k].hay = 0;
			if (len > 0) { afsk12_cuenta.de[nc - 1]++; entrega(tr, len, forma, 1, en, JUNTAS, dura); }
			continue;
		}
		/* las pruebas: primero cada bit dudoso solo, luego de dos en dos y luego de tres en tres (lo más probable,
		 * primero); c[] son los que se cambian esta vez, de menor a mayor */
		while (cola[k].hay && presupuesto > 0) {
			const int nc = cola[k].nc, np = nc == 3 && cola[k].np > TRES_DE ? TRES_DE : cola[k].np;
			for (int j = 0; j < nc; j++) c[j] = cola[k].p[i[j]];
			afsk12_cuenta.intentos++; presupuesto -= cola[k].il ? cola[k].fin * CUESTA_IL : cola[k].fin;
			if (prueba(k, c, nc)) { cola[k].resuelta = 1; cola[k].listo = cola[k].en + ESPERA; break; }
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
/* FX.25 y las tramas largas (de AX.25 y de IL2P), con ax25.c y el primer decisor. Sin su arreglo de AX.25, que prueba
 * todos los bits de la trama: aquí sobra, y de él salían dos de cada tres tramas falsas. Y solo mientras entra algo
 * (hay banderas, o va por mitad de un bloque): buscar la marca de FX.25 en cada bit es lo más caro de todo */
static void a_ax25(int b)
{
	const ax25_fec_t *const x = fec_rx.fec;
	if (ahora - visto_en >= 150u * spb && !x->fx_on && !x->il_state) return;
	const int su_arreglo = ax25_fix_bits;
	ax25_fix_bits = 0;
	if (g3) { ax25_rx_bit2(&fec_rx, (int)((uint32_t)b ^ dl0 >> 16 ^ dl0 >> 11) & 1, b); dl0 = (dl0 << 1 | (uint32_t)b) & 0x1FFFF; }
	else ax25_rx_bit(&fec_rx, b);
	ax25_fix_bits = su_arreglo;
}

/* se queda con los últimos bits (el último de la bandera y, en G3RUH, los 17 de antes) para la trama que venga */
static void conserva(decisor_t *d)
{
	if (d->n > pre + 1) {
		for (int i = 0; i <= pre; i++) { const int j = d->n - pre - 1 + i; if (BIT(d->bits, j)) d->bits[i >> 3] |= (uint8_t)(1 << (i & 7)); else d->bits[i >> 3] &= (uint8_t)~(1 << (i & 7)); }
		d->n = (uint16_t)(pre + 1);
	}
	d->np = 0;
}
static void bit(decisor_t *d, int tono, int fiable)     /* tono: el bit como llega; fiable: 0 nada, 255 del todo */
{
	if (d->n >= MAXBITS) { conserva(d); d->sh = 0; }
	if (tono) d->bits[d->n >> 3] |= (uint8_t)(1 << (d->n & 7)); else d->bits[d->n >> 3] &= (uint8_t)~(1 << (d->n & 7));
	/* apunta el bit entre los menos fiables, en su sitio */
	int j = d->np < APUNTA ? d->np++ : APUNTA;
	if (j == APUNTA) { if (fiable >= d->cuanto[APUNTA - 1]) j = -1; else j = APUNTA - 1; }
	if (j >= 0) {
		while (j > 0 && d->cuanto[j - 1] > fiable) { d->cuanto[j] = d->cuanto[j - 1]; d->donde[j] = d->donde[j - 1]; j--; }
		d->cuanto[j] = (uint8_t)fiable; d->donde[j] = d->n;
	}
	d->n++;
	if (d->il == 2) {               /* por dentro de una trama IL2P: no hay banderas que buscar */
		visto_en = ahora;
		if (d->n >= d->il_fin) cierra_il(d);
		return;
	}
	d->il_acc = (d->il_acc << 1 | (uint32_t)tono) & 0xFFFFFF;
	if (!d->il) {                   /* la sincronía, con un bit mal como mucho, del derecho o del revés */
		const uint32_t x = d->il_acc ^ IL2P_SYNC, y = x ^ 0xFFFFFF;
		if (!(x & (x - 1)) || !(y & (y - 1))) { d->il = 1; d->il_inv = (uint8_t)((y & (y - 1)) == 0); d->il_fin = 0; }
	} else if (!(++d->il_fin & 7)) {
		d->il_hdr[(d->il_fin >> 3) - 1] = (uint8_t)(d->il_inv ? ~d->il_acc : d->il_acc);
		if (d->il_fin == IL2P_HDR_ALL * 8) {    /* la cabecera entera: si es buena, lo que sigue es su cuerpo */
			uint8_t h[IL2P_HDR];
			const int e = il2p_header(d->il_hdr, h), sz = e < 0 ? -1 : il2p_payload_size(h);
			d->il = 0;
			if (sz > 0 && (sz + IL2P_CRC) * 8 <= MAXBITS) {
				memcpy(d->il_hdr, h, IL2P_HDR); d->il_hfix = (uint8_t)e; d->il_fin = (uint16_t)((sz + IL2P_CRC) * 8);
				d->il = 2; d->n = 0; d->np = 0;
				return;
			}
			if (sz > 0 && d == &dec[0] && !fec_rx.fec->il_state) {       /* no cabe aquí: a ax25.c, desde la sincronía (que no ha visto) */
				for (int i = 23; i >= 0; i--) ax25_rx_bit(&fec_rx, (int)(IL2P_SYNC >> i & 1) ^ d->il_inv);
				for (int i = 0; i < IL2P_HDR_ALL * 8; i++) ax25_rx_bit(&fec_rx, (d->il_hdr[i >> 3] >> (7 - (i & 7)) & 1) ^ d->il_inv);
			}
		}
	}
	const int lv = g3 && d->n > 17 ? nivel(d->bits, d->n - 1) : tono, uno = lv == d->lv;
	d->lv = (uint8_t)lv;
	d->sh = (uint8_t)(d->sh >> 1 | (uno ? 0x80 : 0));
	if (d == &dec[0]) {             /* ¿entra una trama? Dos banderas seguidas la abren (una sola la da el ruido cada dos por tres) y siete unos la cierran */
		ult16 = (uint16_t)(ult16 >> 1 | (uno ? 0x8000 : 0));
		unos0 = uno ? (uint8_t)(unos0 < 255 ? unos0 + 1 : 255) : 0;
		if (ult16 == 0x7E7E) dentro = 1; else if (unos0 >= 7) dentro = 0;
		if (dentro) visto_en = ahora;
	}
	if (d->sh != 0x7E) return;
	cierra(d);
	conserva(d);
}

static void arranca(afsk12_fn cb, int fsk)
{
	da = cb;
	g3 = (uint8_t)fsk; spb = fsk ? 5 : 10; pre = fsk ? 17 : 0; ndec = fsk ? NDEC5 : NDEC; dl0 = 0;
	memset(ent, 0, sizeof ent); memset(mez, 0, sizeof mez); memset(dec, 0, sizeof dec); memset(vista, 0, sizeof vista); memset(cola, 0, sizeof cola); memset(hecha, 0, sizeof hecha);
	memset(&afsk12_cuenta, 0, sizeof afsk12_cuenta);
	ie = im = io = 0; pico[0] = pico[1] = valle[0] = valle[1] = 0; amp[0] = amp[1] = 0; nivel_au = TOPE / GANA_MAX; ahora = 0; visto_en = 0x80000000u; ult16 = 0; dentro = unos0 = 0;
	ax25_rx_init(&fec_rx, &fec_mem, de_ax25, 0);
}
void afsk12_inicio(afsk12_fn cb) { arranca(cb, 0); }
void g3ruh_inicio(afsk12_fn cb) { arranca(cb, 1); }
int afsk12_ocupado(void) { return ahora - visto_en < 150u * spb; }
/* FSK de dos niveles (G3RUH, el de 9600 y el de 4800): lo que sale del discriminador, a cinco muestras por bit. Un
 * paso-bajo; el pico y el valle, y de ellos el medio; varios decisores que cortan a distintas alturas, cada uno con su
 * reloj, que se ajusta con el sitio exacto de cada cruce; y el valor del bit, en su mitad, entre dos muestras */
void g3ruh_muestras(const int16_t *x, int n)
{
	decisor_t *const r = &dec[0];           /* el reloj es uno, el del primero: los demás solo cortan a otra altura */
	for (int k = 0; k < n; k++, ahora++) {
		ent[ie] = ent[ie + G5_NB] = x[k];
		ie = (uint8_t)(ie + 1 == G5_NB ? 0 : ie + 1);
		const int16_t *e = &ent[ie];
		int32_t v = g5_bajo[G5_NB / 2] * e[G5_NB / 2];
		for (int i = 0; i < G5_NB / 2; i++) v += g5_bajo[i] * (e[i] + e[G5_NB - 1 - i]);
		v >>= 14;
		const int32_t q = v * 256;
		pico[0] += q > pico[0] ? ((q - pico[0]) * 179) >> 8 : (q - pico[0]) >> 12;
		valle[0] += q < valle[0] ? ((q - valle[0]) * 179) >> 8 : ((q - valle[0]) + 4095) >> 12;
		const int32_t mitad = (pico[0] - valle[0]) >> 9, u = v - ((pico[0] + valle[0]) >> 9), antes = r->reloj;
		const int tono = u > 0;
		r->reloj = (int32_t)((uint32_t)r->reloj + PASO5 + (uint32_t)r->frec);
		if (tono != r->tono) {          /* un cruce, entre la muestra anterior y esta: ahí debería estar el borde del bit */
			const int32_t du = r->u - u;
			int32_t fr = du ? r->u * 256 / du : 128;        /* dónde, de 0 (en la anterior) a 256 (en esta). Cabe en 32 bits: u no pasa de 2^17 */
			fr = fr < 0 ? 0 : fr > 256 ? 256 : fr;
			const int32_t fase = (int32_t)((uint32_t)r->reloj - (PASO5 >> 8) * (uint32_t)(256 - fr));       /* la del reloj en el cruce */
			r->tono = (uint8_t)tono;
			r->reloj = (int32_t)((uint32_t)r->reloj - (uint32_t)(fase >> INERCIA5));
			/* y si los cruces llegan siempre pronto o siempre tarde, es que el reloj (el de quien emite o el nuestro)
			 * va a otro paso: se le sigue, hasta un 3 %, y se olvida poco a poco, que el ruido también empuja */
			r->frec -= (fase >> KI5) + (r->frec >> OLVIDO5);
			if (r->frec > (int32_t)(PASO5 / 32)) r->frec = (int32_t)(PASO5 / 32); else if (r->frec < -(int32_t)(PASO5 / 32)) r->frec = -(int32_t)(PASO5 / 32);
		}
		if (antes > 0 && r->reloj < 0) {        /* ha pasado la mitad del bit: su valor, ahí */
			const uint32_t hace = ((uint32_t)r->reloj - 0x80000000u) / (PASO5 >> 8);        /* de 0 a 256 de muestra */
			const int32_t um = u - (((u - r->u) * (int32_t)(hace > 256 ? 256 : hace)) >> 8), lado = mitad >> 4;
			for (int i = 0; i < NDEC5; i++) {
				const int32_t w = um - desv[i] * lado;
				const uint32_t aw = (uint32_t)(w < 0 ? -w : w), f = mitad > 0 ? aw * 255u / (uint32_t)mitad : 0;
				bit(&dec[i], w > 0, f > 255 ? 255 : (int)f);
			}
			a_ax25(um > 0);
		}
		r->u = u;
	}
}
void afsk12_muestras(const int16_t *x, int n)
{
	for (int k = 0; k < n; k++, ahora++) {
		/* el audio, a un mismo nivel: sube con el pico en el acto y baja en un sexto de segundo, 64 veces como mucho */
		int32_t v = x[k];
		const int32_t a = v < 0 ? -v : v;
		if (a > nivel_au) nivel_au = a; else nivel_au -= (nivel_au >> 11) + 1;
		if (nivel_au < TOPE / GANA_MAX) nivel_au = TOPE / GANA_MAX;
		v = v * (TOPE * 256 / nivel_au) / 256;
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
			d->reloj = (int32_t)((uint32_t)d->reloj + PASO + (uint32_t)d->frec);
			if (tono != d->tono) {          /* un cambio de tono: ahí está el borde del bit. Y como en FSK, se sigue el paso del reloj */
				d->tono = (uint8_t)tono;
				d->frec -= (d->reloj >> KI) + (d->frec >> OLVIDO);
				if (d->frec > (int32_t)(PASO / 32)) d->frec = (int32_t)(PASO / 32); else if (d->frec < -(int32_t)(PASO / 32)) d->frec = -(int32_t)(PASO / 32);
				d->reloj = (int32_t)(((int64_t)d->reloj * INERCIA) >> 8);
			}
			if (antes > 0 && d->reloj < 0) {        /* mitad del bit */
				uint32_t ao = (uint32_t)(o < 0 ? -o : o), tt = (uint32_t)total;
				while (ao >> 23) { ao >>= 1; tt >>= 1; }
				const uint32_t f = ao * 255u / (tt + 1);
				bit(d, tono, f > 255 ? 255 : (int)f);
				if (!i) a_ax25(tono);
			}
		}
	}
}
