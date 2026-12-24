/* Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later */
/* Registros del AT32F423 que usa el diagnóstico, y ninguno más.
 * Se comprueban contra el SVD del fabricante con tools/check_regs.py. */
#ifndef REGS_H
#define REGS_H
#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))

#define GPIO_BASE(port) (0x40020000u + 0x400u * (port))
#define GPIO_CFGR(p)  REG(GPIO_BASE(p) + 0x00u)
#define GPIO_OMODE(p) REG(GPIO_BASE(p) + 0x04u)
#define GPIO_ODRVR(p) REG(GPIO_BASE(p) + 0x08u)
#define GPIO_PULL(p)  REG(GPIO_BASE(p) + 0x0Cu)
#define GPIO_IDT(p)   REG(GPIO_BASE(p) + 0x10u)
#define GPIO_SCR(p)   REG(GPIO_BASE(p) + 0x18u)
#define GPIO_MUXL(p)  REG(GPIO_BASE(p) + 0x20u)
#define GPIO_MUXH(p)  REG(GPIO_BASE(p) + 0x24u)
#define GPIO_CLR(p)   REG(GPIO_BASE(p) + 0x28u)

#define CRM_CTRL    REG(0x40023800u)
#define CRM_CFG     REG(0x40023808u)
#define CRM_AHBRST1 REG(0x40023810u)
#define CRM_APB1RST REG(0x40023820u)
#define CRM_APB2RST REG(0x40023824u)
#define CRM_AHBEN1  REG(0x40023830u)
#define CRM_APB1EN  REG(0x40023840u)
#define CRM_APB2EN  REG(0x40023844u)
#define CRM_PICLKS  REG(0x40023868u)
#define CRM_BPDC    REG(0x40023870u)
#define CRM_CTRLSTS REG(0x40023874u)
#define CRM_MISC1   REG(0x400238A0u)
#define CRM_MISC2   REG(0x400238A4u)

#define WDT_CMD REG(0x40003000u)
#define WDT_DIV REG(0x40003004u)
#define WDT_RLD REG(0x40003008u)
#define WDT_STS REG(0x4000300Cu)

#define USART2_BASE 0x40004400u
#define USART6_BASE 0x40011400u
#define USART_STS(b)   REG((b) + 0x00u)
#define USART_DT(b)    REG((b) + 0x04u)
#define USART_BAUDR(b) REG((b) + 0x08u)
#define USART_CTRL1(b) REG((b) + 0x0Cu)
#define USART_CTRL2(b) REG((b) + 0x10u)
#define USART_CTRL3(b) REG((b) + 0x14u)

#define ADC1_STS   REG(0x40012000u)
#define ADC1_CTRL1 REG(0x40012004u)
#define ADC1_CTRL2 REG(0x40012008u)
#define ADC1_SPT1  REG(0x4001200Cu)
#define ADC1_SPT2  REG(0x40012010u)
#define ADC1_OSQ1  REG(0x4001202Cu)
#define ADC1_OSQ3  REG(0x40012034u)
#define ADC1_ODT   REG(0x4001204Cu)
#define ADC1_MISC  REG(0x400120D0u) /* no está en el SVD; sí en el driver de Artery */
#define ADCCOM_CCTRL REG(0x40012304u)

/* Cortex-M4 */
#define SYST_CSR   REG(0xE000E010u)
#define NVIC_ICER(n) REG(0xE000E180u + 4u * (n))
#define NVIC_ICPR(n) REG(0xE000E280u + 4u * (n))
#define SCB_VTOR   REG(0xE000ED08u)
#define SCB_CFSR   REG(0xE000ED28u)
#define DEMCR      REG(0xE000EDFCu)
#define DWT_CTRL   REG(0xE0001000u)
#define DWT_CYCCNT REG(0xE0001004u)

#define DEBUG_IDCODE  REG(0xE0042000u)
#define FLASH_SIZE_KB REG(0x1FFFF7E0u)
#endif
