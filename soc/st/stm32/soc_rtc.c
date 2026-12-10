/*
 * STM32F1/F4 RTC backend (LSE, 1 Hz).
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"

int soc_rtc_init(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
#else
	RCC->APB1ENR |= RCC_APB1ENR_PWREN;
#endif
	PWR->CR |= PWR_CR_DBP;
	RCC->BDCR |= RCC_BDCR_LSEON;
	for (uint32_t i = 0; i < 1000000U; i++) {
		if (RCC->BDCR & RCC_BDCR_LSERDY)
			break;
	}
	if (!(RCC->BDCR & RCC_BDCR_LSERDY))
		return -1;
#if defined(STM32F103xE)
	RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_LSE;
#else
	RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_0;
#endif
	RCC->BDCR |= RCC_BDCR_RTCEN;

#if defined(STM32F103xE)
	RTC->CRL |= RTC_CRL_CNF;
	RTC->PRLL = 32767U;
	RTC->PRLH = 0;
	RTC->CRL &= ~RTC_CRL_CNF;
	while (!(RTC->CRL & RTC_CRL_RTOFF))
		;
#else
	RTC->WPR = 0xCAU;
	RTC->WPR = 0x53U;
	RTC->ISR |= RTC_ISR_INIT;
	while (!(RTC->ISR & RTC_ISR_INITF))
		;
	RTC->PRER = (127U << 16) | 255U;
	RTC->TR = 0;
	RTC->DR = 0x00210101U;
	RTC->ISR &= ~RTC_ISR_INIT;
#endif
	return 0;
}

uint32_t soc_rtc_get(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	return (RTC->CNTH << 16) | (RTC->CNTL & 0xFFFFU);
#else
	return (uint32_t)RTC->TR;
#endif
}

void soc_rtc_set(const void *base, uint32_t value)
{
	(void)base;
#if defined(STM32F103xE)
	RTC->CRL |= RTC_CRL_CNF;
	RTC->CNTH = value >> 16;
	RTC->CNTL = value & 0xFFFFU;
	RTC->CRL &= ~RTC_CRL_CNF;
	while (!(RTC->CRL & RTC_CRL_RTOFF))
		;
#else
	RTC->ISR |= RTC_ISR_INIT;
	while (!(RTC->ISR & RTC_ISR_INITF))
		;
	RTC->TR = value;
	RTC->ISR &= ~RTC_ISR_INIT;
#endif
}
