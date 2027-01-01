/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Registros del AT32F423 (biblioteca de Artery, at32f423_dma.h y at32f423_usart.h): canal 3 del DMA1 en anillo, de 8
 * bits, con la petición de recepción del USART6 por el DMAMUX (0x72), y DMAREN (bit 6 de CTRL3) en el USART6.
 * El canal 1 es del audio (audio.c) y el 2, de la pantalla (placa.c) */
#include "cable.h"
#include "regs.h"
#define DMA1_C3CTRL  REG(0x40026030u)
#define DMA1_C3DTCNT REG(0x40026034u)
#define DMA1_C3PADDR REG(0x40026038u)
#define DMA1_C3MADDR REG(0x4002603Cu)
#define DMA1_MUXSEL3 REG(0x40026100u)
#define DMA1_MUXC3   REG(0x4002610Cu)
static uint8_t anillo[CABLE_N];
static uint16_t leido;
static bool va;

void cable_inicio(void)
{
	CRM_AHBEN1 |= 1u << 22;                 /* DMA1 */
	(void)CRM_AHBEN1;
	DMA1_C3CTRL = 0;
	DMA1_MUXSEL3 |= 1u;
	DMA1_MUXC3 = 0x72;                      /* USART6, recepción */
	DMA1_C3PADDR = (uint32_t)(uintptr_t)&USART_DT(USART6_BASE);
	DMA1_C3MADDR = (uint32_t)(uintptr_t)anillo;
	DMA1_C3DTCNT = CABLE_N;
	DMA1_C3CTRL = (1u << 5) | (1u << 7);    /* anillo, la memoria avanza, 8 y 8 bits, del periférico a la memoria */
	DMA1_C3CTRL |= 1u;
	USART_CTRL3(USART6_BASE) |= 1u << 6;    /* DMAREN */
	leido = 0; va = true;
}
int cable_lee(void)
{
	if (!va) return -1;
	const uint32_t c = DMA1_C3DTCNT & 0xFFFFu;
	const uint16_t escrito = c && c <= CABLE_N ? (uint16_t)((CABLE_N - c) % CABLE_N) : leido;
	if (escrito == leido) return -1;
	const uint8_t b = anillo[leido];
	leido = (uint16_t)((leido + 1u) % CABLE_N);
	return b;
}
