/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* La placa para la emisora: pantalla por ventanas, teclado, receptor y flash. SOLO RECEPCIÓN y flash SOLO LECTURA:
 * las escrituras de pines y registros pasan por policy.c del diagnóstico, y las órdenes a la flash por la lista de
 * abajo, que no deja escribir ni borrar aunque la lógica lo pida. */
#include "placa.h"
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

static void lcd_cmd(uint8_t c, const uint8_t *d, unsigned n)
{
	pin_write(P_LCD_DC, false);
	pin_write(P_LCD_CS, false);
	lcd_byte(c);
	pin_write(P_LCD_DC, true);
	while (n--) lcd_byte(*d++);
	pin_write(P_LCD_CS, true);
}

void placa_pantalla(void)
{
	static const uint8_t init[] = {          /* longitud, orden, datos: la de lcd.c, sin las barras */
		1, 0x36, 0x00,  1, 0x3A, 0x05,  5, 0xB2, 0x0C, 0x0C, 0x00, 0x33, 0x33,
		1, 0xB7, 0x35,  1, 0xBB, 0x2B,  1, 0xC0, 0x2C,  1, 0xC2, 0x01,
		1, 0xC3, 0x23,  1, 0xC4, 0x20,  1, 0xC6, 0x0F,  2, 0xD0, 0xA4, 0xA1,
		14, 0xE0, 0xD0, 0x00, 0x05, 0x0E, 0x15, 0x0D, 0x37, 0x43, 0x47, 0x09, 0x15, 0x12, 0x16, 0x19,
		14, 0xE1, 0xD0, 0x00, 0x05, 0x0D, 0x0C, 0x06, 0x2D, 0x44, 0x40, 0x0E, 0x1C, 0x18, 0x16, 0x19,
	};
	pin_output(P_LCD_BL, false, false);
	pin_output(P_LCD_CS, true, false);
	pin_output(P_LCD_SCK, false, false);
	pin_output(P_LCD_MOSI, false, false);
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
	for (int j = 0; j < h; j++) {
		const color_t *p = px + j * salto;
		for (int i = 0; i < w; i++) { lcd_byte((uint8_t)(p[i] >> 8)); lcd_byte((uint8_t)p[i]); }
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
static bool rx_fm;

bool placa_sintoniza(uint32_t hz, bool fm)
{
	if (hz == rx_hz && fm == rx_fm) return rx_hz != 0;
	pin_write(P_SPK_EN, false);
	uint16_t r; bool relay;
	if (!fm || !rx_route(hz, &r, &relay) || !bk_receive(hz)) {
		bk_off(BK_A);
		pin_write(P_ANT_RELAY, false);
		rx_hz = 0; rx_fm = fm;
		return false;
	}
	rx_hz = hz; rx_fm = fm;
	return true;
}

/* Silenciador por niveles, de 0 (abierto) a 9. Medido en la radio:
 * - 2026-12-28 y 12-30, con antena en casa: canal vacío dBm −81 a −87, ruido 73-78, glitch 92-133 (ruido local);
 * - 2026-12-30, sin antena, 433,4375 MHz: vacío dBm −115 a −119, ruido 55-66, glitch 27-55; con el LBE-1420 en una carga
 *   a distintas distancias: −112 ruido 43 glitch 5, −109 ruido 27-30 glitch 0-1, −105 ruido 22, −100 ruido 16-19,
 *   −96 a −89 ruido 14-17, glitch 0.
 * El ruido del BK4819 sigue a la señal y es lo que más distingue; el RSSI acompaña (con antena, el suelo de casa ya
 * pasa de todos los umbrales de dBm, y entonces deciden el ruido y el glitch). Para cerrar hay que pasar el umbral con
 * un margen, para que no corte a golpes en el límite. Nivel 1: abre con −114 dBm aprox.; 4: −109; 9: −90 */
static const uint8_t sq_ruido[10]  = { 127, 52, 46, 40, 34, 29, 25, 21, 18, 16 };
static const uint8_t sq_glitch[10] = { 255, 28, 20, 14, 10, 6, 4, 3, 2, 1 };
static const int16_t sq_dbm[10]    = { -200, -118, -115, -112, -110, -107, -104, -100, -96, -90 };
static bool sq_abierto;

bool placa_nivel(int *dbm, bool *abierto, int sql, placa_rx_t *rx)
{
	if (!rx_hz) { sq_abierto = false; return false; }
	const uint16_t r = bk_read(BK_A, 0x67) & 0x1FFu;      /* 0,5 dB por unidad, 0 = −160 dBm; sin calibrar */
	const uint16_t ruido = bk_read(BK_A, 0x65) & 0x7Fu, glitch = bk_read(BK_A, 0x63) & 0xFFu;
	*dbm = (int)r / 2 - 160;
	const int n = sql < 0 ? 0 : sql > 9 ? 9 : sql;
	if (!n) sq_abierto = true;
	else if (!sq_abierto) sq_abierto = ruido < sq_ruido[n] && glitch < sq_glitch[n] && *dbm >= sq_dbm[n];
	else sq_abierto = ruido < sq_ruido[n] + 6u && glitch < sq_glitch[n] + 10u && *dbm >= sq_dbm[n] - 3;
	*abierto = sq_abierto;
	if (rx) { rx->ruido = ruido; rx->glitch = glitch; }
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
int placa_bateria(int adc)
{
	if (adc < 0) return -1;
	const int dv = adc * 3 / 51 + 2;
	const int pc = (dv - 68) * 100 / (84 - 68);
	return pc < 0 ? 0 : pc > 100 ? 100 : pc;
}

/* ---- flash externa por software, con lista de órdenes permitidas ---- */
static uint8_t nor_dentro;             /* 2: el siguiente byte es la orden */
static bool nor_veto;

static void nor_cs(int activo)
{
	pin_write(P_NOR_CS, !activo);
	nor_dentro = activo ? 2 : 0;
	nor_veto = false;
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
	if (nor_dentro == 2) {
		nor_dentro = 1;
		if (!policy_nor(b)) {                    /* ni permiso de escritura, ni programar, ni borrar: se corta aquí */
			policy_blocked++;
			nor_veto = true;
			pin_write(P_NOR_CS, true);
			return 0xFF;
		}
	}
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
