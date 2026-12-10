/*
 * Portable LED driver.  Board files provide led_config instances.
 * SPDX-License-Identifier: MIT
 */
#include "led.h"
#include "soc.h"

int led_device_init(const struct device *dev)
{
	const struct led_config *cfg = dev->config;
	soc_gpio_clock_enable(cfg->port);
	soc_gpio_config(cfg->port, cfg->pin, SOC_GPIO_OUTPUT_PP,
			SOC_GPIO_NOPULL, 0);
	soc_gpio_set(cfg->port, cfg->pin, cfg->active_low ? 1 : 0);
	return 0;
}

static int led_set(const struct device *dev, int on)
{
	const struct led_config *cfg = dev->config;
	soc_gpio_set(cfg->port, cfg->pin,
		     cfg->active_low ? !on : !!on);
	return 0;
}

static int led_get(const struct device *dev)
{
	const struct led_config *cfg = dev->config;
	int level = soc_gpio_get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

const struct led_api led_api = {
	.set = led_set,
	.get = led_get,
};
