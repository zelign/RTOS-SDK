/*
 * Portable UART driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "usart.h"
#include "soc.h"
#include "system.h"

#include "gpio.h"
static int uart_stm32_init(const void *base, uint32_t pclk_hz, uint32_t baud);
static void uart_stm32_poll_out(const void *base, char c);
static int uart_stm32_poll_in(const void *base);

static const struct uart_config *console_cfg;

int uart_device_init(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->tx_port);
	gpio_stm32_clock_enable(cfg->rx_port);
	gpio_stm32_pin_configure(cfg->tx_port, cfg->tx_pin, GPIO_STM32_AF_PP,
			GPIO_STM32_NOPULL, cfg->tx_af);
	gpio_stm32_pin_configure(cfg->rx_port, cfg->rx_pin, GPIO_STM32_AF_INPUT,
			GPIO_STM32_NOPULL, cfg->rx_af);
	int ret = uart_stm32_init(cfg->base, cfg->pclk_hz,
				cfg->baud ? cfg->baud : CONFIG_USART_BAUD_RATE);
	if (ret == 0 && !console_cfg)
		console_cfg = cfg;
	return ret;
}

static int uart_init_api(const struct device *dev, uint32_t baud)
{
	const struct uart_config *cfg = dev->config;
	return uart_stm32_init(cfg->base, cfg->pclk_hz,
			     baud ? baud : cfg->baud);
}

static void uart_putc_api(const struct device *dev, char c)
{
	const struct uart_config *cfg = dev->config;
	uart_stm32_poll_out(cfg->base, c);
}

static int uart_getc_api(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	return uart_stm32_poll_in(cfg->base);
}

const struct uart_api uart_api = {
	.init = uart_init_api,
	.putc = uart_putc_api,
	.getc = uart_getc_api,
};

void putc_usart1(char c)
{
	if (console_cfg)
		uart_stm32_poll_out(console_cfg->base, c);
}

void puts_usart1(char *s)
{
	if (!s)
		return;
	while (*s)
		putc_usart1(*s++);
}

char getc_usart1_loop(bool *flag)
{
	if (flag)
		*flag = FALSE;
	return console_cfg ? (char)uart_stm32_poll_in(console_cfg->base) : 0;
}

void put32_usart1(int i)
{
	char buf[12];
	int n = 0;
	if (i == 0) {
		putc_usart1('0');
		return;
	}
	if (i < 0) {
		putc_usart1('-');
		i = -i;
	}
	while (i > 0 && n < (int)sizeof(buf)) {
		buf[n++] = (char)('0' + (i % 10));
		i /= 10;
	}
	while (n--)
		putc_usart1(buf[n]);
}


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 USART backend.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


static void uart_clock_enable(USART_TypeDef *uart)
{
#if defined(STM32F103xE)
	if (uart == USART1)
		RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	else if (uart == USART2)
		RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
	else if (uart == USART3)
		RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
#else
	if (uart == USART1)
		RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	else if (uart == USART2)
		RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
	else if (uart == USART3)
		RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
#endif
}

static int uart_stm32_init(const void *base, uint32_t pclk_hz, uint32_t baud)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	if (!uart || !baud)
		return -1;
	uart_clock_enable(uart);
	uart->CR1 = 0;
	uart->BRR = (pclk_hz + baud / 2U) / baud;
	uart->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
	return 0;
}

static void uart_stm32_poll_out(const void *base, char c)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	while (!(uart->SR & USART_SR_TXE))
		;
	uart->DR = (uint8_t)c;
}

static int uart_stm32_poll_in(const void *base)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	while (!(uart->SR & USART_SR_RXNE))
		;
	return (int)(uart->DR & 0xFFU);
}
