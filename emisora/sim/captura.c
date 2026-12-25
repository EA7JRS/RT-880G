/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Simulador: maneja la radio solo con sus teclas y guarda cada pantalla en PPM. Uso: captura carpeta */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "demo.h"

static color_t pant[ALTO][ANCHO];
static void enviar(int x, int y, int w, int h, const color_t *p, int salto, void *c)
{
	(void)c;
	for (int j = 0; j < h; j++) memcpy(&pant[y + j][x], p + j * salto, (size_t)w * sizeof *p);
}
static void guardar(const char *dir, const char *n)
{
	char r[256];
	snprintf(r, sizeof r, "%s/%s.ppm", dir, n);
	FILE *f = fopen(r, "wb");
	if (!f) { perror(r); return; }
	fprintf(f, "P6 %d %d 255\n", ANCHO, ALTO);
	for (int y = 0; y < ALTO; y++) for (int x = 0; x < ANCHO; x++) {
		const color_t c = pant[y][x];
		const unsigned char b[3] = { (unsigned char)((c >> 11) * 255 / 31), (unsigned char)((c >> 5 & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31) };
		fwrite(b, 1, 3, f);
	}
	fclose(f);
}

static mando_t m;
static refresco_t r;
static const char *dir;
static uint32_t pinta(void) { return refrescar(&r, pantalla, &m.v, enviar, 0); }
static void foto(const char *n) { pinta(); guardar(dir, n); }

/* Teclas: 0-9 * # · O OK · B BACK · u d subir y bajar · mayúscula tras ! = mantenida */
static void teclea(const char *s)
{
	static const char k[] = "0123456789*#OudBxya";
	for (; *s; s++) {
		int g = G_CORTA;
		if (*s == ' ') { m.aviso_ms = 0; m.v.aviso[0] = 0; mando_tic(&m, 1100, 0, 0); continue; }
		if (*s == '!') { g = G_LARGA; s++; }
		const char *p = strchr(k, *s);
		if (!p || !*s) { printf("tecla %c\n", *s); return; }
		if (*s == 'u' || *s == 'd') g = G_PASO;
		mando_tecla(&m, (pulsa_t){ (uint8_t)(p - k), (uint8_t)g });
	}
}
static void oye(const char *s) { uint8_t f[340]; const int n = ax25_from_tnc2(s, f, sizeof f); if (!n || !mando_oida(&m, f, n)) printf("no entra: %s\n", s); }

int main(int argc, char **argv)
{
	dir = argc > 1 ? argv[1] : ".";
	static uint8_t tx[256];
	mando_inicio(&m, 0, mem_demo, 3, 7);
	m.v.dbm = -79; m.v.abierto = 1; m.v.bateria = 82;
	m.aj.huso = 1;
	foto("operacion_sin_gps");
	/* el indicativo, con el teclado: F, SETUP de APRS, Callsign */
	teclea("O0dddddO"); foto("ajuste_indicativo");
	teclea("33 2 *#777755577#");
	editor_inicio(&m.ed, 6, "EA7JRS");      /* lo mismo, ya escrito */
	teclea("O!B");
	teclea("O5"); teclea("dddB");           /* baliza por turnos */
	int k = 0;
	for (int i = 0; i < 600; i++) {
		alto_demo = 60 + 45 * sin(i / 95.0) + 12 * sin(i / 23.0);
		segundo(14, 22 + i / 60, i % 60, 36.5297 + i * 0.00003, -6.2924 + i * 0.00005, 12.4, 52.0);
		snprintf((char *)tx, 1, "%s", "");
		mando_tic(&m, 1000, tx, sizeof tx);
		const int t = i - 330;
		while (k < (int)(sizeof aire / sizeof *aire) && aire[k].t <= t) oye(aire[k++].f);
	}
	vfo_mr(&m.vfo); m.vfo.l[0].mem = 2; m.vfo.l[0].c = mem_demo[2].c;
	r.valida = 0; printf("pantalla entera %u bytes\n", (unsigned)pinta()); guardar(dir, "operacion");
	segundo(14, 32, 1, 36.5477, -6.2624, 12.4, 52.0); printf("un segundo más: %u bytes\n", (unsigned)pinta());
	m.v.dbm = -90; printf("solo cambia la señal: %u bytes\n", (unsigned)pinta()); printf("nada cambia: %u bytes\n", (unsigned)pinta());
	teclea("B7#1O"); foto("operacion_b_hf");
	teclea("B433"); foto("operacion_tecleo"); teclea("B");
	teclea("O"); foto("menu_f_aprs"); teclea("d"); foto("menu_f_radio"); teclea("d"); foto("menu_f_nav"); teclea("d"); foto("menu_f_sistema");
	teclea("!3"); foto("menu_f_asignar"); teclea("4 B");
	teclea("!O"); foto("ajustes");
	teclea("dO"); foto("ajustes_aprs"); teclea("dddOd"); foto("ajustes_cambiar"); teclea("BB");
	teclea("8436"); foto("ajustes_buscar"); teclea("Odd"); foto("ajustes_tema_noche"); teclea("B!B");
	teclea("!3#"); teclea("d"); foto("estaciones"); teclea("OO"); foto("brujula");
	teclea("#"); foto("gps"); teclea("#"); foto("altitud"); teclea("#"); foto("reloj"); teclea("!B");
	teclea("!3OO"); teclea("!BO6"); teclea("!B");
	teclea("!2"); foto("mensajes");
	teclea("dO "); teclea("O855 666 999 0333 33 0222 2 6 444 66 666 1B "); 
	teclea("O888 666 999 03 33 0222 2 6 444 66 666 "); foto("escribir"); teclea("O "); foto("conversacion"); teclea("#O"); foto("rapidos"); teclea("3uuuO"); foto("mensaje_guardado"); teclea("!B");
	teclea("O5"); foto("baliza"); teclea("!B");
	m.aj.programa[3] = FN_MAP;
	teclea("O4"); foto("mapa"); teclea("**"); foto("mapa_cerca"); teclea("##"); teclea("!B");
	m.aj.rumbo_arriba = m.v.rumbo_arriba = 1; teclea("O4d"); foto("mapa_rumbo"); teclea("!B"); m.aj.rumbo_arriba = m.v.rumbo_arriba = 0;
	{ const mando_t antes = m;             /* hombre al agua, y dos minutos después */
	teclea("!a ");
	for (int i = 0; i < 130; i++) { segundo(14, 32 + (i + 2) / 60, (i + 2) % 60, 36.5477 + i * 0.00002, -6.2624 + i * 0.00004, 6.2, 58.0); mando_tic(&m, 1000, 0, 0); }
	foto("mob"); teclea("!BO4"); foto("mob_mapa"); teclea("!a"); foto("mob_acabar");
	m = antes; m.aviso_ms = 0; }
	teclea("!**"); foto("bloqueo"); teclea("!* ");
	teclea("!OddddOdO"); foto("ajustes_fabrica"); teclea("BuO"); foto("acerca"); teclea("!B");
	m.v.dbm = -48; m.aj.tema = m.v.tema = TEMA_CLARO; foto("operacion_claro"); m.v.tema = TEMA_NOCHE; foto("operacion_noche");
	teclea("!3"); foto("estaciones_noche"); m.v.tema = TEMA_OSCURO;
	const char *f[] = { "EA7ZZA-9", "EA7ZZC-13" }, *n[] = { "ficha_movil", "ficha_meteo" };
	for (int i = 0; i < 2; i++) { m.v.cual = P_FICHA; strcpy(m.v.con, f[i]); m.v.boton = (uint8_t)i; foto(n[i]); }
	gps_tick(120000); m.v.cual = P_RELOJ; foto("reloj_sin_gps");
	return 0;
}
