/*
 * Portable key driver.  Board files provide key_config instances.
 * SPDX-License-Identifier: MIT
 */
#include "key.h"
#include "soc.h"

#include "gpio.h"
int key_device_init(const struct device *dev)
{
	const struct key_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->port);
	gpio_stm32_pin_configure(cfg->port, cfg->pin, GPIO_STM32_INPUT,
			cfg->pull_up ? GPIO_STM32_PULLUP : GPIO_STM32_PULLDOWN, 0);
	return 0;
}

static int key_pressed(const struct device *dev)
{
	const struct key_config *cfg = dev->config;
	int level = gpio_stm32_pin_get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

const struct key_api key_api = {
	.pressed = key_pressed,
};
