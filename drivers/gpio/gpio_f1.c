/*
 * STM32F1 GPIO driver (CRL/CRH based).
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include <stm32f1xx.h>
#include "gpio_f1.h"

#define GPIO_MODE_INPUT 0
#define GPIO_MODE_OUT_10 1
#define GPIO_MODE_OUT_2 2
#define GPIO_MODE_OUT_50 3

static int gpio_configure(const void *port_ptr, uint8_t pin, uint8_t mode,
			  uint8_t cnf)
{
	GPIO_TypeDef *port = (GPIO_TypeDef *)port_ptr;
	if (!port || pin > 15)
		return -1;
	gpio_f1_clock_enable(port);

	volatile uint32_t *reg = (pin < 8) ? &port->CRL : &port->CRH;
	uint32_t shift = (pin & 7U) * 4U;
	uint32_t value = ((uint32_t)cnf << 2) | (mode & 0x3U);
	*reg = (*reg & ~(0xFU << shift)) | (value << shift);
	return 0;
}

static void gpio_set_pin(const void *port_ptr, uint8_t pin, int value)
{
	GPIO_TypeDef *port = (GPIO_TypeDef *)port_ptr;
	if (!port || pin > 15)
		return;
	if (value)
		port->BSRR = (1U << pin);
	else
		port->BRR = (1U << pin);
}

static int gpio_get_pin(const void *port_ptr, uint8_t pin)
{
	GPIO_TypeDef *port = (GPIO_TypeDef *)port_ptr;
	if (!port || pin > 15)
		return -1;
	return (port->IDR & (1U << pin)) ? 1 : 0;
}

static const struct gpio_api gpio_f1_api = {
	.configure = gpio_configure,
	.set = gpio_set_pin,
	.get = gpio_get_pin,
};

static int gpio_f1_init(const struct device *dev)
{
	(void)dev;
	RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN |
			RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
			RCC_APB2ENR_IOPDEN | RCC_APB2ENR_IOPEEN |
			RCC_APB2ENR_IOPFEN | RCC_APB2ENR_IOPGEN;
	return 0;
}

DEVICE_DEFINE(gpio, "stm32f1-gpio", gpio_f1_init, NULL, NULL, &gpio_f1_api,
	      DEVICE_INIT_EARLY);
