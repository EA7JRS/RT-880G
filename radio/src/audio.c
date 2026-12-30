/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* El audio del receptor por DMA (audio.h). Registros del AT32F423 (SVD de Artery y su biblioteca at32f423_adc.c,
 * at32f423_dma.c): TMR3 con su desbordamiento como TRGOUT (PTOS = 010), ADC1 con el grupo ordinario disparado por
 * TMR3TRGOUT (OCTESEL = 3) en flanco de subida y pidiendo DMA en cada conversión (OCDMAEN, OCDRCEN), y el canal 1 del
 * DMA1 en anillo, con su petición por el DMAMUX (REQSEL 5 = ADC1). */
#include "audio.h"
#include "board.h"
#include "regs.h"

#define TMR3_CTRL1  REG(0x40000400u)
#define TMR3_CTRL2  REG(0x40000404u)
#define TMR3_DIV    REG(0x40000428u)
#define TMR3_PR     REG(0x4000042Cu)
#define TMR3_SWEVT  REG(0x40000414u)
#define ADC1_PSQ    REG(0x40012038u)
#define ADC1_PDT1   REG(0x4001203Cu)
#define DMA1_C1CTRL REG(0x40026008u)
#define DMA1_C1DTCNT REG(0x4002600Cu)
#define DMA1_C1PADDR REG(0x40026010u)
#define DMA1_C1MADDR REG(0x40026014u)
#define DMA1_MUXSEL REG(0x40026100u)
#define DMA1_MUXC1  REG(0x40026104u)

static volatile uint16_t anillo[AUDIO_N];
static unsigned leido;                  /* posición del siguiente a leer */
static bool en_marcha;
static int32_t dc = 2048 << 8;          /* continua, Q8 */
static uint32_t perdidas;

static bool espera(volatile uint32_t *r, uint32_t m, uint32_t v) { for (uint32_t i = 0; i < 100000u; i++) if ((*r & m) == v) return true; return false; }

bool audio_inicio(uint32_t hclk_mhz)
{
	CRM_AHBEN1 |= 1u << 22;                 /* DMA1 */
	CRM_APB1EN |= 1u << 1;                  /* TMR3 */
	(void)CRM_APB1EN;
	/* el ADC: a HCLK / 2 (60 MHz con 120: el máximo es 80), PA5 con 92,5 ciclos (1,75 µs) */
	ADC1_CTRL2 = 0;
	ADCCOM_CCTRL &= ~(15u << 16);
	ADC1_SPT2 = (ADC1_SPT2 & ~(7u << 15)) | (5u << 15);
	ADC1_OSQ1 = 0;                          /* una conversión por disparo */
	ADC1_OSQ3 = ADC_AUDIO;
	ADC1_MISC = 9;
	ADC1_CTRL2 = 1;                         /* ADCEN */
	if (!espera(&ADC1_STS, 1u << 6, 1u << 6)) return false;
	ADC1_CTRL2 = 1u | (1u << 3);            /* calibración */
	if (!espera(&ADC1_CTRL2, 1u << 3, 0)) return false;
	ADC1_CTRL2 = 1u | (1u << 2);
	if (!espera(&ADC1_CTRL2, 1u << 2, 0)) return false;
	/* el DMA, en anillo de 16 bits */
	DMA1_C1CTRL = 0;
	DMA1_MUXSEL = 1;                        /* las peticiones por el DMAMUX */
	DMA1_MUXC1 = 5;                         /* ADC1 */
	DMA1_C1PADDR = (uint32_t)(uintptr_t)&ADC1_ODT;
	DMA1_C1MADDR = (uint32_t)(uintptr_t)anillo;
	DMA1_C1DTCNT = AUDIO_N;
	DMA1_C1CTRL = (1u << 5) | (1u << 7) | (1u << 8) | (1u << 10) | (2u << 12);     /* anillo, memoria incrementa, 16 y 16 bits, prioridad alta */
	DMA1_C1CTRL |= 1u;
	/* el ADC: ordinario por TMR3TRGOUT en flanco de subida, con DMA; el preempt por programa */
	ADC1_CTRL2 = 1u | (1u << 8) | (1u << 9) | (7u << 16) | (3u << 24) | (1u << 28);
	/* TMR3: 12 000 desbordamientos por segundo */
	TMR3_CTRL1 = 0;
	TMR3_DIV = 0;
	TMR3_PR = hclk_mhz * 1000000u / AUDIO_HZ - 1u;
	TMR3_CTRL2 = 2u << 4;                   /* TRGOUT = desbordamiento */
	TMR3_SWEVT = 1;                         /* carga el periodo */
	TMR3_CTRL1 = 1u;
	leido = 0; en_marcha = true;
	return true;
}

static unsigned escrito(void) { const unsigned c = DMA1_C1DTCNT & 0xFFFFu; return c && c <= AUDIO_N ? (AUDIO_N - c) % AUDIO_N : 0; }

int audio_lee(int16_t *x, int max)
{
	if (!en_marcha) return 0;
	const unsigned w = escrito();
	unsigned hay = (w + AUDIO_N - leido) % AUDIO_N;
	if (hay > AUDIO_N - 32u) { perdidas++; leido = (w + 32u) % AUDIO_N; hay = AUDIO_N - 32u; }    /* dio la vuelta */
	int n = 0;
	while (hay-- && n < max) {
		const int32_t v = (int32_t)(anillo[leido] & 0xFFFu);
		leido = (leido + 1u) % AUDIO_N;
		dc += ((v << 8) - dc) >> 10;    /* la continua, con unos 85 ms de constante */
		int32_t s = ((v << 8) - dc) >> 4;               /* 12 bits a 16: ×16 */
		x[n++] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
	}
	return n;
}

int audio_canal(unsigned canal)
{
	if (!en_marcha) return -1;
	/* una del grupo preempt: los cuatro puestos con el mismo canal, por si el ADC usa el último con un solo puesto */
	ADC1_PSQ = (0u << 20) | canal | canal << 5 | canal << 10 | canal << 15;
	ADC1_STS = ~(1u << 2);
	ADC1_CTRL2 |= 1u << 22;                 /* PCSWTRG */
	if (!espera(&ADC1_STS, 1u << 2, 1u << 2)) return -1;
	const int v = (int)(ADC1_PDT1 & 0xFFFu);
	ADC1_STS = ~(1u << 2);
	return v;
}

uint32_t audio_perdidas(void) { return perdidas; }
