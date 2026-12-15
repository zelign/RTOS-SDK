/*
 * Portable GPIO driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "gpio.h"
#include "soc.h"
#include "autoconfig.h"

#include "gpio.h"
#if defined(CONFIG_GPIO)
int gpio_device_init(const struct device *dev)
{
	(void)dev;
	return 0;
}

static int gpio_configure(const struct device *dev, const void *port,
			  uint8_t pin, int mode, int pull, uint8_t af)
{
	(void)dev;
	gpio_stm32_clock_enable(port);
	return gpio_stm32_pin_configure(port, pin, (enum gpio_stm32_mode)mode,
			       (enum gpio_stm32_pull)pull, af);
}

static void gpio_set(const struct device *dev, const void *port, uint8_t pin,
		     int value)
{
	(void)dev;
	gpio_stm32_pin_set(port, pin, value);
}

static int gpio_get(const struct device *dev, const void *port, uint8_t pin)
{
	(void)dev;
	return gpio_stm32_pin_get(port, pin);
}

const struct gpio_api gpio_api = {
	.configure = gpio_configure,
	.set = gpio_set,
	.get = gpio_get,
};

DEVICE_DEFINE(gpio, "gpio", gpio_device_init, NULL, NULL, &gpio_api,
	      DEVICE_INIT_EARLY);
#endif /* CONFIG_GPIO */


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 clock and GPIO backend.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"
#include "autoconfig.h"

#if defined(STM32F103xE)
static int gpio_clock_enable_f1(GPIO_TypeDef *port)
{
	if (port == GPIOA)
		RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
	else if (port == GPIOB)
		RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
	else if (port == GPIOC)
		RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
	else if (port == GPIOD)
		RCC->APB2ENR |= RCC_APB2ENR_IOPDEN;
	else if (port == GPIOE)
		RCC->APB2ENR |= RCC_APB2ENR_IOPEEN;
	else if (port == GPIOF)
		RCC->APB2ENR |= RCC_APB2ENR_IOPFEN;
	else if (port == GPIOG)
		RCC->APB2ENR |= RCC_APB2ENR_IOPGEN;
	(void)RCC->APB2ENR;
	return 0;
}

static int gpio_config_f1(GPIO_TypeDef *port, uint8_t pin,
			  enum gpio_stm32_mode mode,
			  enum gpio_stm32_pull pull, uint8_t af)
{
	volatile uint32_t *reg = (pin < 8) ? &port->CRL : &port->CRH;
	uint32_t shift = (pin & 7U) * 4U;
	uint32_t value;
	(void)af;

	switch (mode) {
	case GPIO_STM32_INPUT:
		value = (pull == GPIO_STM32_NOPULL) ? 0x4U : 0x8U;
		break;
	case GPIO_STM32_OUTPUT_PP:
		value = 0x2U;
		break;
	case GPIO_STM32_OUTPUT_OD:
		value = 0x6U;
		break;
	case GPIO_STM32_AF_PP:
		value = 0xAU;
		break;
	case GPIO_STM32_AF_OD:
		value = 0xEU;
		break;
	case GPIO_STM32_AF_INPUT:
		value = 0x4U;
		break;
	case GPIO_STM32_ANALOG:
		value = 0x0U;
		break;
	default:
		return -1;
	}
	*reg = (*reg & ~(0xFU << shift)) | (value << shift);
	if (mode == GPIO_STM32_INPUT && pull != GPIO_STM32_NOPULL)
		gpio_stm32_pin_set(port, pin, pull == GPIO_STM32_PULLUP);
	return 0;
}
#else
static int gpio_clock_enable_f4(GPIO_TypeDef *port)
{
	if (port == GPIOA)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	else if (port == GPIOB)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
	else if (port == GPIOC)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
	else if (port == GPIOD)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
	else if (port == GPIOE)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
	else if (port == GPIOF)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOFEN;
	else if (port == GPIOG)
		RCC->AHB1ENR |= RCC_AHB1ENR_GPIOGEN;
	(void)RCC->AHB1ENR;
	return 0;
}

static int gpio_config_f4(GPIO_TypeDef *port, uint8_t pin,
			  enum gpio_stm32_mode mode,
			  enum gpio_stm32_pull pull, uint8_t af)
{
	uint32_t moder = (mode == GPIO_STM32_INPUT) ? 0U :
			 (mode == GPIO_STM32_OUTPUT_PP ||
			  mode == GPIO_STM32_OUTPUT_OD) ? 1U : 2U;
	if (mode == GPIO_STM32_ANALOG)
		moder = 3U;
	port->MODER = (port->MODER & ~(3U << (pin * 2U))) |
		      (moder << (pin * 2U));
	port->OTYPER = (port->OTYPER & ~(1U << pin)) |
		       ((mode == GPIO_STM32_OUTPUT_OD ||
			 mode == GPIO_STM32_AF_OD) ? (1U << pin) : 0U);
	port->OSPEEDR |= (3U << (pin * 2U));
	uint32_t pupd = (pull == GPIO_STM32_PULLUP) ? 1U :
			(pull == GPIO_STM32_PULLDOWN) ? 2U : 0U;
	port->PUPDR = (port->PUPDR & ~(3U << (pin * 2U))) |
		      (pupd << (pin * 2U));
	if (mode == GPIO_STM32_AF_PP || mode == GPIO_STM32_AF_OD ||
	    mode == GPIO_STM32_AF_INPUT) {
		uint32_t idx = pin >> 3;
		uint32_t shift = (pin & 7U) * 4U;
		port->AFR[idx] = (port->AFR[idx] & ~(0xFU << shift)) |
				 ((uint32_t)af << shift);
	}
	return 0;
}
#endif

int gpio_stm32_clock_enable(const void *port)
{
#if defined(STM32F103xE)
	return gpio_clock_enable_f1((GPIO_TypeDef *)port);
#else
	return gpio_clock_enable_f4((GPIO_TypeDef *)port);
#endif
}

int gpio_stm32_pin_configure(const void *port, uint8_t pin, enum gpio_stm32_mode mode,
		    enum gpio_stm32_pull pull, uint8_t af)
{
#if defined(STM32F103xE)
	return gpio_config_f1((GPIO_TypeDef *)port, pin, mode, pull, af);
#else
	return gpio_config_f4((GPIO_TypeDef *)port, pin, mode, pull, af);
#endif
}

void gpio_stm32_pin_set(const void *port, uint8_t pin, int value)
{
	GPIO_TypeDef *gpio = (GPIO_TypeDef *)port;
	if (value)
		gpio->BSRR = (1U << pin);
	else
		gpio->BSRR = (1U << (pin + 16U));
}

int gpio_stm32_pin_get(const void *port, uint8_t pin)
{
	return (((GPIO_TypeDef *)port)->IDR & (1U << pin)) ? 1 : 0;
}
