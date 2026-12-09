/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Cortex-M3 system control space definitions.
 * Register values come from the ARMv7-M architecture; the STM32F1 IRQ
 * numbers match the device vector table in startup_stm32f103.S.
 */

#ifndef __CORTEX_M3_H__
#define __CORTEX_M3_H__

#define PRIORITY_MAX_BIT_NUM 4

#define SCS_BASE_ADDR 0xE000E000
#define SYST_BASE_ADDR 0xE000E010
#define SYST_CSR (SYST_BASE_ADDR + 0x0)
#define SYST_RVR (SYST_BASE_ADDR + 0x04)
#define SYST_CVR (SYST_BASE_ADDR + 0x08)
#define SYST_CALIB (SYST_BASE_ADDR + 0x0C)

#define DISABLE_SYST (*(volatile unsigned int *)SYST_CSR &= ~0x1)

#define ISER_BASE_ADDR 0xE000E100
#define ICER_BASE_ADDR 0xE000E180
#define ISPR_BASE_ADDR 0xE000E200
#define ICPR_BASE_ADDR 0xE000E280
#define IABR_BASE_ADDR 0xE000E300
#define IP_BASE_ADDR 0xE000E400

#define SHPR_1 (SCS_BASE_ADDR + 0x18)
#define SHPR_BASE_ADDR (SHPR_1)
#define SHPR_2 (SCS_BASE_ADDR + 0x1C)
#define SHPR_3 (SCS_BASE_ADDR + 0x20)

#define SCB_BASE_ADDR 0xE000ED00
#define CPUID (SCB_BASE_ADDR + 0x0)
#define ICSR (SCB_BASE_ADDR + 0x4)
#define VTOR (SCB_BASE_ADDR + 0x8)
#define AIRCR (SCB_BASE_ADDR + 0x0C)
#define SCR (SCB_BASE_ADDR + 0x10)
#define CCR (SCB_BASE_ADDR + 0x14)

/* Exception number = 16 + STM32F1 IRQ number. */
enum EXC_NUM {
	SYS_RST = 1,
	SYS_NMI = 2,
	SYS_HWF = 3,
	SYS_MMF = 4,
	SYS_BSF = 5,
	SYS_UGF = 6,
	SYS_SVC = 11,
	SYS_DBM = 12,
	SYS_PSV = 14,
	SYS_STK = 15,

	INT_WDG = 16,
	INT_PVD = 17,
	INT_TAMPER = 18,
	INT_RTC = 19,
	INT_FLASH = 20,
	INT_RCC = 21,
	INT_EXTI0 = 22,
	INT_EXTI1 = 23,
	INT_EXTI2 = 24,
	INT_EXTI3 = 25,
	INT_EXTI4 = 26,
	INT_DMA1_CH1 = 27,
	INT_DMA1_CH2 = 28,
	INT_DMA1_CH3 = 29,
	INT_DMA1_CH4 = 30,
	INT_DMA1_CH5 = 31,
	INT_DMA1_CH6 = 32,
	INT_DMA1_CH7 = 33,
	INT_ADC1_2 = 34,
	INT_USB_HP = 35,
	INT_USB_LP = 36,
	INT_CAN1_RX1 = 37,
	INT_CAN1_SCE = 38,
	INT_EXTI9_5 = 39,
	INT_TIM1_BRK = 40,
	INT_TIM1_UP = 41,
	INT_TIM1_TRG_COM = 42,
	INT_TIM1_CC = 43,
	INT_TIM2 = 44,
	INT_TIM3 = 45,
	INT_TIM4 = 46,
	INT_I2C1_EV = 47,
	INT_I2C1_ER = 48,
	INT_I2C2_EV = 49,
	INT_I2C2_ER = 50,
	INT_SPI1 = 51,
	INT_SPI2 = 52,
	INT_USART1 = 53,
	INT_USART2 = 54,
	INT_USART3 = 55,
	INT_EXTI15_10 = 56,
	INT_RTC_ALARM = 57,
	INT_USB_WAKEUP = 58,
	INT_TIM8_BRK = 59,
	INT_TIM8_UP = 60,
	INT_TIM8_TRG_COM = 61,
	INT_TIM8_CC = 62,
	INT_ADC3 = 63,
	INT_FSMC = 64,
	INT_SDIO = 65,
	INT_TIM5 = 66,
	INT_SPI3 = 67,
	INT_UART4 = 68,
	INT_UART5 = 69,
	INT_TIM6 = 70,
	INT_TIM7 = 71,
	INT_DMA2_CH1 = 72,
	INT_DMA2_CH2 = 73,
	INT_DMA2_CH3 = 74,
	INT_DMA2_CH4_5 = 75,
};

enum priority_group {
	EMPT_4_SUB_0 = 0x03,
	EMPT_3_SUB_1 = 0x04,
	EMPT_2_SUB_2 = 0x05,
	EMPT_1_SUB_3 = 0x06,
	EMPT_0_SUB_4 = 0x07,
};

#endif
