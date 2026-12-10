/*
 * STM32F1/F4 clock and GPIO backend.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"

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
			  enum soc_gpio_mode mode,
			  enum soc_gpio_pull pull, uint8_t af)
{
	volatile uint32_t *reg = (pin < 8) ? &port->CRL : &port->CRH;
	uint32_t shift = (pin & 7U) * 4U;
	uint32_t value;
	(void)af;

	switch (mode) {
	case SOC_GPIO_INPUT:
		value = (pull == SOC_GPIO_NOPULL) ? 0x4U : 0x8U;
		break;
	case SOC_GPIO_OUTPUT_PP:
		value = 0x2U;
		break;
	case SOC_GPIO_OUTPUT_OD:
		value = 0x6U;
		break;
	case SOC_GPIO_AF_PP:
		value = 0xAU;
		break;
	case SOC_GPIO_AF_OD:
		value = 0xEU;
		break;
	case SOC_GPIO_AF_INPUT:
		value = 0x4U;
		break;
	case SOC_GPIO_ANALOG:
		value = 0x0U;
		break;
	default:
		return -1;
	}
	*reg = (*reg & ~(0xFU << shift)) | (value << shift);
	if (mode == SOC_GPIO_INPUT && pull != SOC_GPIO_NOPULL)
		soc_gpio_set(port, pin, pull == SOC_GPIO_PULLUP);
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
			  enum soc_gpio_mode mode,
			  enum soc_gpio_pull pull, uint8_t af)
{
	uint32_t moder = (mode == SOC_GPIO_INPUT) ? 0U :
			 (mode == SOC_GPIO_OUTPUT_PP ||
			  mode == SOC_GPIO_OUTPUT_OD) ? 1U : 2U;
	if (mode == SOC_GPIO_ANALOG)
		moder = 3U;
	port->MODER = (port->MODER & ~(3U << (pin * 2U))) |
		      (moder << (pin * 2U));
	port->OTYPER = (port->OTYPER & ~(1U << pin)) |
		       ((mode == SOC_GPIO_OUTPUT_OD ||
			 mode == SOC_GPIO_AF_OD) ? (1U << pin) : 0U);
	port->OSPEEDR |= (3U << (pin * 2U));
	uint32_t pupd = (pull == SOC_GPIO_PULLUP) ? 1U :
			(pull == SOC_GPIO_PULLDOWN) ? 2U : 0U;
	port->PUPDR = (port->PUPDR & ~(3U << (pin * 2U))) |
		      (pupd << (pin * 2U));
	if (mode == SOC_GPIO_AF_PP || mode == SOC_GPIO_AF_OD ||
	    mode == SOC_GPIO_AF_INPUT) {
		uint32_t idx = pin >> 3;
		uint32_t shift = (pin & 7U) * 4U;
		port->AFR[idx] = (port->AFR[idx] & ~(0xFU << shift)) |
				 ((uint32_t)af << shift);
	}
	return 0;
}
#endif

int soc_clock_init(void)
{
#if defined(STM32F103xE)
	RCC->CR |= RCC_CR_HSEON;
	while (!(RCC->CR & RCC_CR_HSERDY))
		;
	FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;
	RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 |
		    RCC_CFGR_PPRE2_DIV1 | RCC_CFGR_PLLSRC |
		    RCC_CFGR_PLLMULL9;
	RCC->CR |= RCC_CR_PLLON;
	while (!(RCC->CR & RCC_CR_PLLRDY))
		;
	RCC->CFGR |= RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
		;
	SystemCoreClock = 72000000U;
#else
	RCC->CR |= RCC_CR_HSEON;
	while (!(RCC->CR & RCC_CR_HSERDY))
		;
	FLASH->ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN |
		     FLASH_ACR_ICEN | FLASH_ACR_DCEN;
	RCC->PLLCFGR = (8U << RCC_PLLCFGR_PLLM_Pos) |
		       (336U << RCC_PLLCFGR_PLLN_Pos) |
		       (0U << RCC_PLLCFGR_PLLP_Pos) |
		       (7U << RCC_PLLCFGR_PLLQ_Pos) |
		       RCC_PLLCFGR_PLLSRC_HSE;
	RCC->CR |= RCC_CR_PLLON;
	while (!(RCC->CR & RCC_CR_PLLRDY))
		;
	RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 |
		    RCC_CFGR_PPRE2_DIV2;
	RCC->CFGR |= RCC_CFGR_SW_PLL;
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
		;
	SystemCoreClock = 168000000U;
#endif
	return 0;
}

uint32_t soc_clock_hz(void)
{
	return SystemCoreClock;
}

void soc_delay_us(uint32_t us)
{
	uint32_t loops = us * (SystemCoreClock / 4000000U);
	while (loops--)
		__asm volatile("nop");
}

int soc_gpio_clock_enable(const void *port)
{
#if defined(STM32F103xE)
	return gpio_clock_enable_f1((GPIO_TypeDef *)port);
#else
	return gpio_clock_enable_f4((GPIO_TypeDef *)port);
#endif
}

int soc_gpio_config(const void *port, uint8_t pin, enum soc_gpio_mode mode,
		    enum soc_gpio_pull pull, uint8_t af)
{
#if defined(STM32F103xE)
	return gpio_config_f1((GPIO_TypeDef *)port, pin, mode, pull, af);
#else
	return gpio_config_f4((GPIO_TypeDef *)port, pin, mode, pull, af);
#endif
}

void soc_gpio_set(const void *port, uint8_t pin, int value)
{
	GPIO_TypeDef *gpio = (GPIO_TypeDef *)port;
	if (value)
		gpio->BSRR = (1U << pin);
	else
		gpio->BSRR = (1U << (pin + 16U));
}

int soc_gpio_get(const void *port, uint8_t pin)
{
	return (((GPIO_TypeDef *)port)->IDR & (1U << pin)) ? 1 : 0;
}
