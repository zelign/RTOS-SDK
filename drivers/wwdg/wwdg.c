/*
 * Portable window watchdog driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 *
 * Starting the watchdog is an explicit application action.  Initialisation
 * only enables the peripheral clock, so a board that never starts the
 * watchdog can still boot when the device is present.
 */
#include "wwdg.h"
#include "soc.h"

#define WWDG_COUNTER_MAX 0x7FU

static int wwdg_clock_enable(void)
{
#if defined(STM32F103xE) || defined(STM32F407xx)
	RCC->APB1ENR |= RCC_APB1ENR_WWDGEN;
	(void)RCC->APB1ENR;
	return 0;
#else
	return -1;
#endif
}

int wwdg_device_init(const struct device *dev)
{
	const struct wwdg_config *cfg;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct wwdg_config *)dev->config;
	if (!cfg->base)
		return -1;
	return wwdg_clock_enable();
}

static int wwdg_start(const struct device *dev, uint32_t counter,
		      uint32_t window)
{
	const struct wwdg_config *cfg;

	if (!dev || !dev->config || counter > WWDG_COUNTER_MAX ||
	    counter < 0x40U || window > WWDG_COUNTER_MAX || counter <= window)
		return -1;
	cfg = (const struct wwdg_config *)dev->config;
	if (wwdg_clock_enable() != 0)
		return -1;
	{
		WWDG_TypeDef *wwdg = (WWDG_TypeDef *)cfg->base;
		/* Prescaler 1, window value from the caller, then activate. */
		wwdg->CFR = window;
		wwdg->CR = counter | WWDG_CR_WDGA;
	}
	return 0;
}

static int wwdg_feed(const struct device *dev, uint32_t counter)
{
	const struct wwdg_config *cfg;
	WWDG_TypeDef *wwdg;

	if (!dev || !dev->config || counter > WWDG_COUNTER_MAX ||
	    counter < 0x40U)
		return -1;
	cfg = (const struct wwdg_config *)dev->config;
	wwdg = (WWDG_TypeDef *)cfg->base;
	if (!wwdg)
		return -1;
	wwdg->CR = (wwdg->CR & WWDG_CR_WDGA) | counter;
	return 0;
}

static uint32_t wwdg_get(const struct device *dev)
{
	const struct wwdg_config *cfg;

	if (!dev || !dev->config)
		return 0;
	cfg = (const struct wwdg_config *)dev->config;
	return cfg->base ? ((WWDG_TypeDef *)cfg->base)->CR & WWDG_CR_T : 0;
}

const struct wwdg_api wwdg_api = {
	.start = wwdg_start,
	.feed = wwdg_feed,
	.get = wwdg_get,
};
