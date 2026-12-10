/*
 * Portable key driver.  Board files provide key_config instances.
 * SPDX-License-Identifier: MIT
 */
#include "key.h"
#include "soc.h"

int key_device_init(const struct device *dev)
{
	const struct key_config *cfg = dev->config;
	soc_gpio_clock_enable(cfg->port);
	soc_gpio_config(cfg->port, cfg->pin, SOC_GPIO_INPUT,
			cfg->pull_up ? SOC_GPIO_PULLUP : SOC_GPIO_PULLDOWN, 0);
	return 0;
}

static int key_pressed(const struct device *dev)
{
	const struct key_config *cfg = dev->config;
	int level = soc_gpio_get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

const struct key_api key_api = {
	.pressed = key_pressed,
};
