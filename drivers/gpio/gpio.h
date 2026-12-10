#ifndef __GPIO_H__
#define __GPIO_H__
#include "device.h"
#include "soc.h"
#include "driver_api.h"
enum gpio_stm32_mode {
	GPIO_STM32_INPUT = 0,
	GPIO_STM32_OUTPUT_PP,
	GPIO_STM32_OUTPUT_OD,
	GPIO_STM32_AF_PP,
	GPIO_STM32_AF_OD,
	GPIO_STM32_AF_INPUT,
	GPIO_STM32_ANALOG,
};

enum gpio_stm32_pull {
	GPIO_STM32_NOPULL = 0,
	GPIO_STM32_PULLUP,
	GPIO_STM32_PULLDOWN,
};

int gpio_stm32_clock_enable(const void *port);
int gpio_stm32_pin_configure(const void *port, uint8_t pin,
			     enum gpio_stm32_mode mode,
			     enum gpio_stm32_pull pull, uint8_t af);
void gpio_stm32_pin_set(const void *port, uint8_t pin, int value);
int gpio_stm32_pin_get(const void *port, uint8_t pin);

extern const struct gpio_api gpio_api;
int gpio_device_init(const struct device *dev);
#endif
