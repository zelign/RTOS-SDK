/*
 * Portable RTC driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "rtc.h"
#include "soc.h"

static int rtc_stm32_init(const void *base);
static uint32_t rtc_stm32_get(const void *base);
static void rtc_stm32_set(const void *base, uint32_t value);

int rtc_device_init(const struct device *dev)
{
	const struct rtc_config *cfg = dev->config;
	return rtc_stm32_init(cfg->base);
}
static uint32_t rtc_get(const struct device *dev)
{
	const struct rtc_config *cfg = dev->config;
	return rtc_stm32_get(cfg->base);
}
static void rtc_set(const struct device *dev, uint32_t v)
{
	const struct rtc_config *cfg = dev->config;
	rtc_stm32_set(cfg->base, v);
}
const struct rtc_api rtc_api = {
	.init = rtc_device_init,
	.get = rtc_get,
	.set = rtc_set,
};


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 RTC backend (LSE, 1 Hz).
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"

#define RTC_WAIT_LOOPS 1000000U

static int rtc_wait_flag(volatile uint32_t *reg, uint32_t mask)
{
	for (uint32_t i = 0; i < RTC_WAIT_LOOPS; i++) {
		if (*reg & mask)
			return 0;
	}
	return -1;
}

static int rtc_stm32_init(const void *base)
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
	if (rtc_wait_flag(&RTC->CRL, RTC_CRL_RTOFF) != 0)
		return -1;
#else
	/* Preserve an initialized calendar across CLI and ST-Link resets. */
	if (RTC->ISR & RTC_ISR_INITS)
		return 0;
	RTC->WPR = 0xCAU;
	RTC->WPR = 0x53U;
	RTC->ISR |= RTC_ISR_INIT;
	if (rtc_wait_flag(&RTC->ISR, RTC_ISR_INITF) != 0)
		return -1;
	RTC->PRER = (127U << 16) | 255U;
	RTC->TR = 0;
	RTC->DR = 0x00210101U;
	RTC->ISR &= ~RTC_ISR_INIT;
#endif
	return 0;
}

static uint32_t rtc_stm32_get(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	return (RTC->CNTH << 16) | (RTC->CNTL & 0xFFFFU);
#else
	/* Reading DR releases the calendar shadow lock taken by TR. */
	uint32_t tr = RTC->TR;
	(void)RTC->DR;
	return tr;
#endif
}

static void rtc_stm32_set(const void *base, uint32_t value)
{
	(void)base;
#if defined(STM32F103xE)
	RTC->CRL |= RTC_CRL_CNF;
	RTC->CNTH = value >> 16;
	RTC->CNTL = value & 0xFFFFU;
	RTC->CRL &= ~RTC_CRL_CNF;
	if (rtc_wait_flag(&RTC->CRL, RTC_CRL_RTOFF) != 0)
		return;
#else
	RTC->ISR |= RTC_ISR_INIT;
	if (rtc_wait_flag(&RTC->ISR, RTC_ISR_INITF) != 0)
		return;
	RTC->TR = value;
	RTC->ISR &= ~RTC_ISR_INIT;
#endif
}
