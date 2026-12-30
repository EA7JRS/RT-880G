/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El reloj de la emisora: de los 8 MHz del arranque (HICK, startup.c) a 120 MHz con el PLL. Sin cristal externo: la 1.16
 * tampoco lo tiene encendido (CRM_CTRL heredado 0x03008483, HEXTEN a 0). Secuencia y límites del SDK y de la hoja de
 * datos de Artery (AT32F423, tabla 12): con la LDO en 1,2 V, la de arranque, el AHB llega a 120 MHz y el APB1 a la
 * frecuencia del AHB; de 97 a 128 MHz, 3 ciclos de espera de la flash. No se toca la LDO.
 * Por qué 120 y no 96 o 144: los armónicos del reloj y de su mitad (el ADC va a HCLK / 2). Con 96 (y 48) caen en 144,000 y
 * 432,000 MHz; con 144 (y 72), en 144 y 432 también. Con 120 (y 60), en 120, 180, 240, 360, 420 y 480: ninguno en 144–146
 * ni en 430–440 MHz (docs/drivers/01-mcu-at32f423.md, «Reloj»).
 *   PLL = 8 MHz × NS / MS = 960 MHz (500 a 1000), y el sistema = PLL / FR / 2 = 960 / 4 / 2 = 120 MHz */
#include "reloj.h"
#include "regs.h"

#define CRM_PLLCFG  REG(0x40023804u)
#define FLASH_PSR   REG(0x40023C00u)

static bool espera(volatile uint32_t *r, uint32_t mascara, uint32_t quiero)
{
	for (uint32_t i = 0; i < 200000u; i++) if ((*r & mascara) == quiero) return true;
	return false;
}

int reloj_trim(void) { return (int)(CRM_CTRL >> 2 & 63u); }

int reloj_retoca(int pasos)
{
	static int fabrica = -1;
	const int ahora = reloj_trim();
	if (fabrica < 0) fabrica = ahora;
	const int nuevo = ahora + pasos;
	if (nuevo < 0 || nuevo > 63 || nuevo < fabrica - 12 || nuevo > fabrica + 12) return -1;
	/* solo HICKTRIM; HICKCAL (con su clave) no se toca. El PLL sigue al HICK, como con el ACC de Artery */
	CRM_CTRL = (CRM_CTRL & ~(63u << 2)) | ((uint32_t)nuevo << 2);
	return nuevo;
}

bool reloj_120mhz(void)
{
	if ((CRM_CFG & 0xCu) != 0) return false;                /* solo desde el HICK de 8 MHz del arranque */
	FLASH_PSR = 0x150u | 3u;                                 /* primero las esperas de la flash */
	if ((FLASH_PSR & 7u) != 3u) return false;
	CRM_CTRL &= ~(1u << 24);                                 /* PLL apagado para configurarlo */
	if (!espera(&CRM_CTRL, 1u << 25, 0)) return false;
	CRM_MISC1 |= 1u << 12;                                   /* hickdiv como en crm_pll_config() del SDK con el HICK */
	__asm volatile ("isb" ::: "memory");                   /* erratas ES0010: HICKDIV solo con el PLL apagado (1.9.2) y
	                                                          * nunca en la misma escritura que HICK_TO_SCLK (1.9.1) */
	CRM_PLLCFG = (0u << 22) | (2u << 16) | (120u << 6) | 1u; /* HICK, FR /4, NS 120, MS 1 */
	CRM_CTRL |= 1u << 24;
	if (!espera(&CRM_CTRL, 1u << 25, 1u << 25)) { CRM_CTRL &= ~(1u << 24); FLASH_PSR = 0x150u; return false; }
	CRM_CFG &= ~0xFCF0u;                                     /* AHB, APB1 y APB2 sin dividir */
	CRM_MISC2 |= 0x30u;                                      /* paso gradual, como en el arranque */
	CRM_CFG = (CRM_CFG & ~3u) | 2u;                          /* el PLL como reloj del sistema */
	const bool ok = espera(&CRM_CFG, 0xCu, 0x8u);
	CRM_MISC2 &= ~0x30u;
	if (!ok) { CRM_CFG &= ~3u; espera(&CRM_CFG, 0xCu, 0); CRM_CTRL &= ~(1u << 24); FLASH_PSR = 0x150u; }
	return ok;
}
