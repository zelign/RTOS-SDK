/*
 * STM32F1/F4 FSMC backend for a 16-bit NE4 LCD bus.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"

int soc_fsmc_init(const void *base, uint32_t bcr, uint32_t btr)
{
	(void)base;
#if defined(STM32F103xE)
	RCC->AHBENR |= RCC_AHBENR_FSMCEN;
#else
	RCC->AHB3ENR |= RCC_AHB3ENR_FSMCEN;
#endif
	FSMC_Bank1->BTCR[6] = bcr;
	FSMC_Bank1->BTCR[7] = btr;
	FSMC_Bank1E->BWTR[3] = btr;
	return 0;
}
