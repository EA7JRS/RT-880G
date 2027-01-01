/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La placa para la emisora: pantalla por ventanas, teclado, receptor y flash. SOLO RECEPCIÓN: las
 * escrituras de pines y registros pasan por policy.c del diagnóstico, y las órdenes a la flash por la lista de abajo,
 * que solo deja escribir y borrar en nuestras dos zonas aunque la lógica pida otra cosa. */
#include "placa.h"
#include "silen.h"
#include "drivers.h"
#include "hal.h"
#include "policy.h"
#include "teclas.h"
#include "regs.h"
#include "util.h"

/* ---- pantalla ST7789: vertical, 240 × 320, RGB (docs/drivers/06; MADCTL 0x00 confirmado en la radio) ---- */
/* Directo al registro, sin pasar por policy_pin(): SCK y MOSI de la pantalla (PB3, PB5) no tienen nada que ver con la
 * emisión, y así cada bit cuesta unas pocas instrucciones (con pin_write la primera pantalla tardaba varios segundos). */
#define LCD_SCK_BIT (1u << PIN_NUM(P_LCD_SCK))
#define LCD_MOSI_BIT (1u << PIN_NUM(P_LCD_MOSI))
_Static_assert(PIN_PORT(P_LCD_SCK) == PORT_B && PIN_PORT(P_LCD_MOSI) == PORT_B, "SCK y MOSI de la pantalla en el puerto B");
static void lcd_byte(uint8_t b)
{
	for (int i = 7; i >= 0; i--) {
		if ((b >> i) & 1) GPIO_SCR(PORT_B) = LCD_MOSI_BIT; else GPIO_CLR(PORT_B) = LCD_MOSI_BIT;
		GPIO_SCR(PORT_B) = LCD_SCK_BIT;
		__asm volatile("nop\n nop");             /* a 120 MHz, que el pulso alto pase de los 15 ns del ST7789 */
		GPIO_CLR(PORT_B) = LCD_SCK_BIT;
	}
}

/* SPI3 por hardware (función alternativa 6 en PB3 y PB5, la que usa fábrica; manual de referencia 2.04, tabla 6-2) a
 * PCLK1 / 4 = 30 MHz con 120 MHz (la hoja del ST7789VW admite 62,5): sus armónicos caen en 120, 150, 420 y 450 MHz, ninguno
 * en 144–146 ni en 430–440. Solo emisión, por una línea (SLBEN + SLBTD), modo 0 como los bits a mano, CS por programa.
 * Los puntos van en tramas de 16 bits por el canal 2 del DMA1 (DMAMUX 15 = SPI3_TX), fila a fila.
 * Con PANTALLA_SPI 0 se vuelve a los bits a mano. */
#ifndef PANTALLA_SPI
#define PANTALLA_SPI 1
#endif
#define SPI3_CTRL1   REG(0x40003C00u)
#define SPI3_CTRL2   REG(0x40003C04u)
#define SPI3_STS     REG(0x40003C08u)
#define SPI3_DT      REG(0x40003C0Cu)
#define DMA1_C2CTRL  REG(0x4002601Cu)
#define DMA1_C2DTCNT REG(0x40026020u)
#define DMA1_C2PADDR REG(0x40026024u)
#define DMA1_C2MADDR REG(0x40026028u)
#define DMA1_MUXSEL2 REG(0x40026100u)
#define DMA1_MUXC2   REG(0x40026108u)
#define SPI_BASE     ((1u << 2) | (1u << 3) | (1u << 8) | (1u << 9) | (1u << 14) | (1u << 15))   /* maestro, /4, CS por programa, solo emisión */
#define SPI_EN       (1u << 6)
#define SPI_16       (1u << 11)
static bool spi_hw;

static bool espera_spi(uint32_t mascara, uint32_t quiero)
{
	for (uint32_t i = 0; i < 100000u; i++) if ((SPI3_STS & mascara) == quiero) return true;
	return false;
}
static void spi_libre(void) { (void)espera_spi(1u << 1, 1u << 1); (void)espera_spi(1u << 7, 0); }   /* vacío y sin trabajo */
static void spi_ancho(bool dieciseis)
{
	spi_libre();
	SPI3_CTRL1 = SPI_BASE | (dieciseis ? SPI_16 : 0);        /* el ancho solo con el SPI parado */
	SPI3_CTRL1 = SPI_BASE | (dieciseis ? SPI_16 : 0) | SPI_EN;
}

static void spi_inicio(void)
{
	CRM_AHBEN1 |= 1u << 22;                                  /* DMA1 */
	CRM_APB1EN |= 1u << 15;                                  /* SPI3 */
	(void)CRM_APB1EN;
	SPI3_CTRL1 = 0; SPI3_CTRL2 = 0;
	pin_af(P_LCD_SCK, 6, PULL_NONE);
	pin_af(P_LCD_MOSI, 6, PULL_NONE);
	spi_ancho(false);
	DMA1_C2CTRL = 0;
	DMA1_MUXSEL2 |= 1u;
	DMA1_MUXC2 = 15;
	DMA1_C2PADDR = (uint32_t)(uintptr_t)&SPI3_DT;
	SPI3_CTRL2 = 1u << 1;                                    /* DMATEN */
	spi_hw = true;
}

static void lcd_out(uint8_t b)
{
	if (!spi_hw) { lcd_byte(b); return; }
	(void)espera_spi(1u << 1, 1u << 1);
	SPI3_DT = b;
}

static void lcd_cmd(uint8_t c, const uint8_t *d, unsigned n)
{
	pin_write(P_LCD_DC, false);
	pin_write(P_LCD_CS, false);
	lcd_out(c);
	if (spi_hw) spi_libre();                                 /* el DC no cambia hasta que salga el último bit */
	pin_write(P_LCD_DC, true);
	while (n--) lcd_out(*d++);
	if (spi_hw) spi_libre();
	pin_write(P_LCD_CS, true);
}

/* Una fila de puntos por el DMA, en tramas de 16 bits (byte alto primero, como pide el ST7789) */
static void lcd_fila_dma(const color_t *p, int w)
{
	DMA1_C2CTRL = 0;
	DMA1_C2MADDR = (uint32_t)(uintptr_t)p;
	DMA1_C2DTCNT = (uint32_t)w;
	DMA1_C2CTRL = (1u << 4) | (1u << 7) | (1u << 8) | (1u << 10) | (1u << 12) | 1u;   /* a periférico, memoria incrementa, 16 y 16 bits */
	for (uint32_t i = 0; i < 200000u && DMA1_C2DTCNT; i++) { }
	DMA1_C2CTRL = 0;
}

void placa_pantalla(void)
{
	static const uint8_t init[] = {          /* longitud, orden, datos: la de lcd.c, sin las barras */
		1, 0x36, 0x00,  1, 0x3A, 0x55,  5, 0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33,
		1, 0xB7, 0x35,  1, 0xBB, 0x2B,  1, 0xC0, 0x2C,  1, 0xC2, 0x01,
		1, 0xC3, 0x23,  1, 0xC4, 0x20,  1, 0xC6, 0x0F,  2, 0xD0, 0xA4, 0xA1,
		14, 0xE0, 0xD0, 0x00, 0x05, 0x0E, 0x15, 0x0D, 0x37, 0x43, 0x47, 0x09, 0x15, 0x12, 0x16, 0x19,
		14, 0xE1, 0xD0, 0x00, 0x05, 0x0D, 0x0C, 0x06, 0x2D, 0x44, 0x40, 0x0E, 0x1C, 0x18, 0x16, 0x19,
	};
	pin_output(P_LCD_BL, false, false);
	pin_output(P_LCD_CS, true, false);
	pin_output(P_LCD_SCK, false, false);
	pin_output(P_LCD_MOSI, false, false);
	if (PANTALLA_SPI) spi_inicio();
	pin_output(P_LCD_DC, true, false);
	pin_output(P_LCD_RST, true, false);
	delay_ms(2);
	pin_write(P_LCD_RST, false); delay_ms(2);
	pin_write(P_LCD_RST, true);  delay_ms(120);
	lcd_cmd(0x11, 0, 0); delay_ms(120);
	for (unsigned i = 0; i < sizeof init; i += 2u + init[i]) lcd_cmd(init[i + 1], &init[i + 2], init[i]);
	lcd_cmd(0x29, 0, 0);
}

void placa_luz(bool encendida) { pin_write(P_LCD_BL, encendida); }

/* Reposo del ST7789VW (reposo.h): primero la luz fuera, luego imagen apagada y SLPIN; al volver, SLPOUT, los 5 ms de la
 * hoja, imagen y luz. La memoria de la pantalla conserva la imagen. */
void placa_dormir(void)
{
	pin_write(P_LCD_BL, false);
	lcd_cmd(0x28, 0, 0);
	lcd_cmd(0x10, 0, 0);
	delay_ms(5);
}

void placa_despertar(void)
{
	lcd_cmd(0x11, 0, 0);
	delay_ms(5);
	lcd_cmd(0x29, 0, 0);
}

/* refrescar() de lienzo.h: un rectángulo de puntos RGB565, fila a fila con salto */
void placa_envia(int x, int y, int w, int h, const color_t *px, int salto, void *ctx)
{
	(void)ctx;
	if (w <= 0 || h <= 0 || x < 0 || y < 0 || x + w > ANCHO || y + h > ALTO) return;
	const uint8_t ca[4] = { 0, (uint8_t)x, 0, (uint8_t)(x + w - 1) };
	const uint8_t ra[4] = { (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)((y + h - 1) >> 8), (uint8_t)(y + h - 1) };
	lcd_cmd(0x2A, ca, 4);
	lcd_cmd(0x2B, ra, 4);
	lcd_cmd(0x2C, 0, 0);
	pin_write(P_LCD_CS, false);
	if (spi_hw) {
		spi_ancho(true);
		for (int j = 0; j < h; j++) lcd_fila_dma(px + j * salto, w);
		spi_ancho(false);                                    /* espera al último punto y vuelve a 8 bits */
	} else {
		for (int j = 0; j < h; j++) {
			const color_t *p = px + j * salto;
			for (int i = 0; i < w; i++) { lcd_byte((uint8_t)(p[i] >> 8)); lcd_byte((uint8_t)p[i]); }
		}
	}
	pin_write(P_LCD_CS, true);
}

/* ---- teclado: bit de keys_scan() (columna·4 + fila, keys.c) → tecla de teclas.h. Las 16 confirmadas con la orden K del
 * diagnóstico en la radio de Manuel (2026-12-29): MENU es la verde (izquierda) y EXIT la naranja (derecha) ---- */
uint32_t placa_teclas(int lateral_adc)
{
	static const uint8_t a_tecla[16] = {
		T_1, T_4, T_7, T_AST, T_2, T_5, T_8, T_0, T_3, T_6, T_9, T_ALM,
		T_OK, T_SUBE, T_BAJA, T_ATRAS,
	};
	const uint16_t m = keys_scan();
	uint32_t t = 0;
	for (unsigned b = 0; b < 16; b++) if (m >> b & 1u) t |= 1u << a_tecla[b];
	/* laterales por el divisor de PC2: en la radio, 1312 la inferior y 2456 la otra (la «ptt2» de util.c); ninguna, 4095 */
	if (lateral_adc >= 0 && lateral_adc <= 1884) t |= 1u << T_LAT2;
	else if (lateral_adc >= 2300 && lateral_adc <= 2716) t |= 1u << T_LAT1;
	return t;
}

/* ---- receptor: BK4819 A, solo FM, solo lo que admite la ruta de fábrica ---- */
static uint32_t rx_hz;
static bool rx_oye;
static bool rx_es_lineal;                       /* AM, banda lateral o telegrafía: rx_lin y rx_agc */
static lineal_t rx_lin;
static lineal_rx_t rx_agc;

/* Freq trim: el cristal del BK4819 desviado t décimas de ppm se corrige pidiendo al sintetizador la frecuencia
 * desplazada lo mismo (como WAVE-X+). La ruta y el silenciador van con la nominal */
static uint32_t con_trim(uint32_t hz, int t) { return (uint32_t)((int64_t)hz + (int64_t)hz * t / 10000000); }
static int rx_trim;
static bool rx_plano;
static uint32_t ped_hz;                         /* lo último que se pidió, se reciba o no */
static bool misma(const lineal_t *l)
{
	if (!l || !rx_es_lineal) return !l && !rx_es_lineal;
	return l->lo_hz == rx_lin.lo_hz && l->r43 == rx_lin.r43 && l->r47 == rx_lin.r47 && l->de_fabrica == rx_lin.de_fabrica && l->prueba == rx_lin.prueba;
}
/* Afinar banda lateral o telegrafía: mismo filtro y a menos de 10 kHz. Ganancia, silenciador y altavoz siguen como están */
static bool afina_fino(uint32_t hz, bool oye, const lineal_t *l, int trim)
{
	if (!rx_hz || !oye || !l || !l->fi_cero || !rx_es_lineal || !rx_lin.fi_cero || l->r43 != rx_lin.r43 || l->r47 != rx_lin.r47) return false;
	const int64_t d = (int64_t)l->lo_hz - rx_lin.lo_hz;
	if (d > 10000 || d < -10000 || !bk_afina(con_trim(l->lo_hz, trim))) return false;
	rx_lin = *l; rx_trim = trim; rx_hz = ped_hz = hz;
	return true;
}
static uint8_t prueba_n;                        /* la receta que suena, de 1 en adelante; 0, ninguna todavía */
static uint16_t prueba_ms;
int placa_prueba_am(unsigned ms)
{
	if (!rx_hz || !rx_es_lineal || !rx_lin.prueba) return 0;
	prueba_ms = (uint16_t)(prueba_ms + ms);
	if (!prueba_n || prueba_ms >= LINEAL_PRUEBA_MS) {
		prueba_n = (uint8_t)(prueba_n % lineal_recetas + 1); prueba_ms = 0;
		const receta_t *r = &lineal_receta[prueba_n - 1];
		(void)bk_receta(r->r43, r->r47, r->r48, r->r7e, r->r2b, r->r3d, r->afc);
		lineal_empieza(&rx_agc);        /* y 160 ms callado: se oye el paso de una a otra */
	}
	return prueba_n;
}
static uint8_t sin_rx;
int placa_sin_rx(void) { return sin_rx; }
bool placa_sintoniza(uint32_t hz, bool oye, const lineal_t *l, bool plano, int trim)
{
	/* con lo que no va por el BK4819 (la radio comercial) también: apagarlo una vez, no en cada vuelta. Hasta la 0.0.5 se
	 * callaba el altavoz cientos de veces por segundo y de la FM comercial solo salían picotazos (Manuel, 2026-12-31) */
	if (hz == ped_hz && oye == rx_oye && trim == rx_trim && misma(l)) {
		if (rx_hz && plano != rx_plano && bk_audio_plano(plano)) rx_plano = plano;      /* sin volver a sintonizar */
		return rx_hz != 0;
	}
	if (afina_fino(hz, oye, l, trim)) return true;
	pin_write(P_SPK_EN, false);
	uint16_t r; bool relay;
	ped_hz = hz;
	rx_trim = trim;
	rx_es_lineal = l != 0;
	prueba_n = 0;
	if (l) { rx_lin = *l; lineal_empieza(&rx_agc); }
	sin_rx = !oye || !rx_route(hz, &r, &relay) ? 1 : !bk_receive(con_trim(l ? l->lo_hz : hz, trim)) ? 2 : l && !bk_lineal(l->r43, l->r47, l->fi_cero, l->de_fabrica) ? 3 : 0;
	if (sin_rx) {
		bk_off(BK_A);
		pin_write(P_ANT_RELAY, false);
		rx_hz = 0; rx_oye = oye;
		if (oye) ped_hz = 0;            /* debía recibir y no ha podido: otra vez en la próxima vuelta */
		return false;
	}
	rx_hz = hz; rx_oye = oye;
	rx_plano = plano && bk_audio_plano(true);       /* bk_receive() deja el normal; si no entra, se reintenta */
	return true;
}

/* Silenciador: el de WAVE-X+ con los umbrales de esta radio (silen.c). El glitch solo va a la traza */
static silen_t silen;

bool placa_nivel(int *dbm, bool *abierto, int sql, placa_rx_t *rx)
{
	if (!rx_hz) { silen.abierto = false; return false; }
	const uint16_t r = bk_read(BK_A, 0x67) & 0x1FFu;      /* 0,5 dB por unidad, 0 = −160 dBm */
	const uint16_t ruido = bk_read(BK_A, 0x65) & 0x7Fu, glitch = bk_read(BK_A, 0x63) & 0xFFu;
	if (rx_es_lineal) {
		const int i = rx_agc.i;
		*abierto = lineal_lee(&rx_agc, rx_lin.fi_cero, sql, r, ruido, dbm);
		if (rx) { rx->ruido = ruido; rx->snr = bk_read(BK_A, 0x61) >> 8; rx->glitch = glitch; rx->suelo = rx_agc.suelo; rx->ganancia = (int16_t)lineal_db(i); }
		if (rx_agc.i != i) bk_ganancia(lineal_palabra(rx_agc.i));
		return true;
	}
	*dbm = (int)r / 2 - 160;
	*abierto = silen_lee(&silen, sql, rx_hz, *dbm, ruido);
	if (rx) { rx->ruido = ruido; rx->snr = bk_read(BK_A, 0x61) >> 8; rx->glitch = glitch; rx->suelo = (int16_t)silen_suelo(&silen, rx_hz); rx->ganancia = 0; }
	return true;
}

void placa_altavoz(bool suena) { pin_write(P_SPK_EN, suena && rx_hz); }
/* El conmutador de audio U501: bajo el BK4819, alto el SI4732. Al cambiar, el altavoz callado */
void placa_audio_si(bool si)
{
	static bool antes;
	if (si == antes) return;
	pin_write(P_SPK_EN, false);
	pin_write(P_AUDIO_SRC, si);
	antes = si;
}
void placa_altavoz_si(bool suena) { pin_write(P_SPK_EN, suena); }

/* LED de arriba: PA13 verde y PA14 rojo, los pines del SWD (la 1.16 también los usa como salidas). Encendido = nivel alto,
 * por confirmar en la radio */
void placa_led(bool verde)
{
	static bool listo;
	if (!listo) { pin_output(P_LED_ROJO, false, false); pin_output(P_LED_VERDE, false, false); listo = true; }
	pin_write(P_LED_VERDE, verde);
	pin_write(P_LED_ROJO, false);
}

/* ---- batería: fórmula de fábrica (décimas de voltio) y 2 celdas de litio, de 6,8 a 8,4 V ---- */
int placa_bateria_dv(int adc) { return adc < 0 ? -1 : adc * 3 / 51 + 2; }

int placa_bateria(int adc)
{
	if (adc < 0) return -1;
	const int dv = placa_bateria_dv(adc);
	const int pc = (dv - 68) * 100 / (84 - 68);
	return pc < 0 ? 0 : pc > 100 ? 100 : pc;
}

/* ---- flash externa por software, con lista de órdenes permitidas ----
 * Segunda barrera, aparte del driver (nor.c): las lecturas, las de policy_nor(); con la escritura permitida (batería bien),
 * además permiso (06), programar (02) y borrar 4 KB (20) **solo si la dirección empieza en una de nuestras dos zonas**
 * (0x0E, 0x0F, 0x3E o 0x3F: nunca la calibración, en 0x00), y el registro 1 solo en volátil (01 justo tras 50) y con
 * 0x00, 0x44 o 0x68. Cualquier otra cosa sube el CS antes de que salga el byte, y el chip no hace nada. */
static uint8_t nor_op, nor_ultima, nor_k;      /* la orden en curso, la anterior completa y los bytes de esta */
static bool nor_veto, nor_escribir;

static void nor_cs(int activo)
{
	if (!activo) nor_ultima = nor_k && !nor_veto ? nor_op : 0;
	pin_write(P_NOR_CS, !activo);
	nor_k = 0;
	nor_veto = false;
}

void placa_nor_escritura(bool si) { nor_escribir = si; }

static bool nor_vale(uint8_t b)
{
	if (nor_k == 0) {
		if (policy_nor(b)) return true;
		if (!nor_escribir) return false;
		return b == 0x06 || b == 0x02 || b == 0x20 || b == 0x50 || (b == 0x01 && nor_ultima == 0x50);
	}
	if (nor_op == 0x02 || nor_op == 0x20) return nor_k != 1 || b == 0x0E || b == 0x0F || b == 0x3E || b == 0x3F;
	if (nor_op == 0x01) return nor_k == 1 && (b == 0x00 || b == 0x44 || b == 0x68);
	return true;
}

/* Como la pantalla: SCK (PB13) y DI (PB15) directos al registro, cada uno con su bit y nada más del puerto B. Con
 * pin_write, leer la zona de la flash al arrancar (memoria_arranca) costaba unos 15 s a 8 MHz y el perro guardián
 * reiniciaba la radio antes de encender la pantalla. El CS sigue pasando por pin_write y la orden por policy_nor(). */
#define NOR_SCK_BIT (1u << PIN_NUM(P_NOR_SCK))
#define NOR_DI_BIT (1u << PIN_NUM(P_NOR_DI))
#define NOR_DO_BIT (1u << PIN_NUM(P_NOR_DO))
_Static_assert(PIN_PORT(P_NOR_SCK) == PORT_B && PIN_PORT(P_NOR_DI) == PORT_B && PIN_PORT(P_NOR_DO) == PORT_B,
	       "SCK, DI y DO de la flash en el puerto B");
static uint8_t nor_x(uint8_t out)
{
	static uint32_t bytes;
	if (!(++bytes & 4095u)) wdt_feed();        /* las lecturas largas no dejan que salte el perro guardián */
	uint8_t in = 0;
	for (int i = 7; i >= 0; i--) {
		if ((out >> i) & 1) GPIO_SCR(PORT_B) = NOR_DI_BIT; else GPIO_CLR(PORT_B) = NOR_DI_BIT;
		GPIO_SCR(PORT_B) = NOR_SCK_BIT;
		in = (uint8_t)((in << 1) | ((GPIO_IDT(PORT_B) & NOR_DO_BIT) ? 1 : 0));
		GPIO_CLR(PORT_B) = NOR_SCK_BIT;
	}
	return in;
}

static uint8_t nor_pasa(uint8_t b)
{
	if (nor_veto) return 0xFF;
	if (!nor_vale(b)) {                          /* se corta aquí, antes de que salga el byte */
		policy_blocked++;
		nor_veto = true;
		pin_write(P_NOR_CS, true);
		return 0xFF;
	}
	if (nor_k == 0) nor_op = b;
	if (nor_k < 255) nor_k++;
	return nor_x(b);
}

static void nor_espera(uint32_t us) { delay_us(us); }

const nor_bus_t placa_nor = { nor_cs, nor_pasa, nor_espera };

void placa_inicio(void)
{
	pin_output(P_NOR_CS, true, false);
	pin_output(P_NOR_SCK, false, false);
	pin_output(P_NOR_DI, false, false);
	pin_input(P_NOR_DO, PULL_UP);
	keys_pins();
}
