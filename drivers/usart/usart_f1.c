/*
 * STM32F1 USART1 driver (PA9 TX / PA10 RX, 115200 8N1 by default).
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include "system.h"
#include <stm32f1xx.h>

static volatile int uart_ready;

static int usart1_init(uint32_t baud)
{
	if (!baud)
		baud = CONFIG_USART_BAUD_RATE;
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	gpio_f1_clock_enable(BOARD_USART1_TX_PORT);
	gpio_f1_clock_enable(BOARD_USART1_RX_PORT);

	/* PA9 alternate-function push-pull, PA10 floating input. */
	BOARD_USART1_TX_PORT->CRH =
		(BOARD_USART1_TX_PORT->CRH &
		 ~(0xFU << ((BOARD_USART1_TX_PIN & 7U) * 4U))) |
		(0xBU << ((BOARD_USART1_TX_PIN & 7U) * 4U));
	BOARD_USART1_RX_PORT->CRH =
		(BOARD_USART1_RX_PORT->CRH &
		 ~(0xFU << ((BOARD_USART1_RX_PIN & 7U) * 4U))) |
		(0x4U << ((BOARD_USART1_RX_PIN & 7U) * 4U));

	USART1->CR1 = 0;
	USART1->BRR = (BOARD_PCLK2_HZ + baud / 2U) / baud;
	USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
	uart_ready = 1;
	return 0;
}

static void usart1_putc(char c)
{
	if (!uart_ready)
		return;
	while (!(USART1->SR & USART_SR_TXE))
		;
	USART1->DR = (uint8_t)c;
}

static int usart1_getc(void)
{
	if (!uart_ready)
		return -1;
	while (!(USART1->SR & USART_SR_RXNE))
		;
	return (int)(USART1->DR & 0xFFU);
}

void putc_usart1(char c)
{
	usart1_putc(c);
}

void puts_usart1(char *s)
{
	if (!s)
		return;
	while (*s)
		usart1_putc(*s++);
}

char getc_usart1_loop(bool *flag)
{
	if (flag)
		*flag = FALSE;
	return (char)usart1_getc();
}

void put32_usart1(int i)
{
	char buf[12];
	int n = 0;
	if (i == 0) {
		usart1_putc('0');
		return;
	}
	if (i < 0) {
		usart1_putc('-');
		i = -i;
	}
	while (i > 0 && n < (int)sizeof(buf)) {
		buf[n++] = (char)('0' + (i % 10));
		i /= 10;
	}
	while (n--)
		usart1_putc(buf[n]);
}

static int uart_api_init(uint32_t baud)
{
	return usart1_init(baud ? baud : CONFIG_USART_BAUD_RATE);
}

static const struct uart_api uart1_api = {
	.init = uart_api_init,
	.putc = usart1_putc,
	.getc = usart1_getc,
};

static int uart1_dev_init(const struct device *dev)
{
	(void)dev;
	return usart1_init(CONFIG_USART_BAUD_RATE);
}

DEVICE_DEFINE(uart1, "z100mini-uart1", uart1_dev_init, NULL, NULL, &uart1_api,
	      DEVICE_INIT_PRE_KERNEL);
