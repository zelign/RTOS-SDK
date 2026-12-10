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

int soc_uart_init(const void *base, uint32_t pclk_hz, uint32_t baud)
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

void soc_uart_putc(const void *base, char c)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	while (!(uart->SR & USART_SR_TXE))
		;
	uart->DR = (uint8_t)c;
}

int soc_uart_getc(const void *base)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	while (!(uart->SR & USART_SR_RXNE))
		;
	return (int)(uart->DR & 0xFFU);
}
