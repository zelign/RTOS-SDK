/*
 * Portable LED driver.  Board files provide led_config instances.
 * SPDX-License-Identifier: MIT
 */
#include "led.h"
#include "soc.h"

#include "gpio.h"
int led_device_init(const struct device *dev)
{
	const struct led_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->port);
	gpio_stm32_pin_configure(cfg->port, cfg->pin, GPIO_STM32_OUTPUT_PP,
			GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_set(cfg->port, cfg->pin, cfg->active_low ? 1 : 0);
	return 0;
}

static int led_set(const struct device *dev, int on)
{
	const struct led_config *cfg = dev->config;
	gpio_stm32_pin_set(cfg->port, cfg->pin,
		     cfg->active_low ? !on : !!on);
	return 0;
}

static int led_get(const struct device *dev)
{
	const struct led_config *cfg = dev->config;
	int level = gpio_stm32_pin_get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

const struct led_api led_api = {
	.set = led_set,
	.get = led_get,
};
