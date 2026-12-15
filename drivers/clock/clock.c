/*
 * Clock facade; the actual PLL setup lives in the SoC layer.
 * SPDX-License-Identifier: MIT
 */
#include "device.h"
#include "soc.h"
#include "autoconfig.h"

#include "clock.h"
#if defined(CONFIG_CLOCK)
uint32_t clock_get_hz(void) { return clock_stm32_get_hz(); }
static int clock_dev_init(const struct device *dev) { (void)dev; return 0; }
DEVICE_DEFINE(clock, "clock", clock_dev_init, NULL, NULL, NULL,
	      DEVICE_INIT_EARLY);
#endif /* CONFIG_CLOCK */


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 system clock and delay backend.
 * SPDX-License-Identifier: MIT
 */
#include "soc.h"
#include "autoconfig.h"

#define CLOCK_TIMEOUT 2000000U

static int clock_wait_cr(uint32_t mask)
{
	for (uint32_t i = 0; i < CLOCK_TIMEOUT; i++) {
		if (RCC->CR & mask)
			return 0;
	}
	return -1;
}

static int clock_wait_sws(uint32_t mask)
{
	for (uint32_t i = 0; i < CLOCK_TIMEOUT; i++) {
		if ((RCC->CFGR & RCC_CFGR_SWS) == mask)
			return 0;
	}
	return -1;
}

int clock_stm32_init(void)
{
	RCC->CR |= RCC_CR_HSION;
	if (clock_wait_cr(RCC_CR_HSIRDY) != 0) {
		/* Without even the internal oscillator there is no safe setup. */
		SystemCoreClock = 16000000U;
		return -1;
	}

	RCC->CR |= RCC_CR_HSEON;
	if (clock_wait_cr(RCC_CR_HSERDY) != 0) {
		/* Keep running from HSI instead of hanging the whole boot. */
		SystemCoreClock = 16000000U;
		return -1;
	}

#if defined(STM32F103xE)
	FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
	RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 |
		    RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_PLLSRC |
		    RCC_CFGR_PLLMULL9;
	RCC->CR |= RCC_CR_PLLON;
	if (clock_wait_cr(RCC_CR_PLLRDY) != 0) {
		SystemCoreClock = 16000000U;
		return -1;
	}
	RCC->CFGR |= RCC_CFGR_SW_PLL;
	if (clock_wait_sws(RCC_CFGR_SWS_PLL) != 0) {
		SystemCoreClock = 16000000U;
		return -1;
	}
	SystemCoreClock = 72000000U;
#else
	FLASH->ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN |
		     FLASH_ACR_ICEN | FLASH_ACR_DCEN;
	RCC->PLLCFGR = (8U << RCC_PLLCFGR_PLLM_Pos) |
		       (336U << RCC_PLLCFGR_PLLN_Pos) |
		       (0U << RCC_PLLCFGR_PLLP_Pos) |
		       (7U << RCC_PLLCFGR_PLLQ_Pos) |
		       RCC_PLLCFGR_PLLSRC_HSE;
	RCC->CR |= RCC_CR_PLLON;
	if (clock_wait_cr(RCC_CR_PLLRDY) != 0) {
		SystemCoreClock = 16000000U;
		return -1;
	}
	RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 |
		    RCC_CFGR_PPRE2_DIV2;
	RCC->CFGR |= RCC_CFGR_SW_PLL;
	if (clock_wait_sws(RCC_CFGR_SWS_PLL) != 0) {
		SystemCoreClock = 16000000U;
		return -1;
	}
	SystemCoreClock = 168000000U;
#endif
	return 0;
}

uint32_t clock_stm32_get_hz(void)
{
	return SystemCoreClock;
}

void clock_delay_us(uint32_t us)
{
	uint32_t loops = us * (SystemCoreClock / 4000000U);
	while (loops--)
		__asm volatile("nop");
}
