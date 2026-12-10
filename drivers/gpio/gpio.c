/*
 * Portable GPIO driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "gpio.h"
#include "soc.h"

int gpio_device_init(const struct device *dev)
{
	(void)dev;
	return 0;
}

static int gpio_configure(const struct device *dev, const void *port,
			  uint8_t pin, int mode, int pull, uint8_t af)
{
	(void)dev;
	soc_gpio_clock_enable(port);
	return soc_gpio_config(port, pin, (enum soc_gpio_mode)mode,
			       (enum soc_gpio_pull)pull, af);
}

static void gpio_set(const struct device *dev, const void *port, uint8_t pin,
		     int value)
{
	(void)dev;
	soc_gpio_set(port, pin, value);
}

static int gpio_get(const struct device *dev, const void *port, uint8_t pin)
{
	(void)dev;
	return soc_gpio_get(port, pin);
}

const struct gpio_api gpio_api = {
	.configure = gpio_configure,
	.set = gpio_set,
	.get = gpio_get,
};

DEVICE_DEFINE(gpio, "gpio", gpio_device_init, NULL, NULL, &gpio_api,
	      DEVICE_INIT_EARLY);
