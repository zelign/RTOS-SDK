/*
 * STM32F1 RTC (LSE 32.768 kHz, 1 Hz counter).
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include <stm32f1xx.h>

static int rtc_init(void)
{
	RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
	PWR->CR |= PWR_CR_DBP;

	RCC->BDCR |= RCC_BDCR_LSEON;
	for (uint32_t i = 0; i < 1000000U; i++) {
		if (RCC->BDCR & RCC_BDCR_LSERDY)
			break;
	}
	if (!(RCC->BDCR & RCC_BDCR_LSERDY))
		return -1;

	RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_LSE;
	RCC->BDCR |= RCC_BDCR_RTCEN;

	RTC->CRL |= RTC_CRL_CNF;
	RTC->PRLL = 32767U;
	RTC->PRLH = 0;
	RTC->CRL &= ~RTC_CRL_CNF;
	while (!(RTC->CRL & RTC_CRL_RTOFF))
		;
	return 0;
}

uint32_t rtc_get_counter(void)
{
	return (RTC->CNTH << 16) | (RTC->CNTL & 0xFFFFU);
}

void rtc_set_counter(uint32_t value)
{
	RTC->CRL |= RTC_CRL_CNF;
	RTC->CNTH = value >> 16;
	RTC->CNTL = value & 0xFFFFU;
	RTC->CRL &= ~RTC_CRL_CNF;
	while (!(RTC->CRL & RTC_CRL_RTOFF))
		;
}

static int rtc_dev_init(const struct device *dev)
{
	(void)dev;
	return rtc_init();
}

DEVICE_DEFINE(rtc, "z100mini-rtc", rtc_dev_init, NULL, NULL, NULL,
	      DEVICE_INIT_PRE_KERNEL);
