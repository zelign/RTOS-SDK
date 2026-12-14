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

#ifdef CONFIG_USART_IRQ_TRIGGER
/* USART1 has one receive register. Buffer bursts while the CLI sleeps or
 * prints a reply. Only the ISR publishes head and the reader publishes tail. */
static uint8_t rx_bytes[256];
static volatile uint8_t rx_head, rx_tail;
static volatile unsigned int rx_overruns;
static unsigned int seen_overruns;

void USART1_IRQHandler(void)
{
	uint32_t sr = USART1->SR;
	if (!(sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_NE |
		    USART_SR_FE | USART_SR_PE)))
		return;
	/* Reading SR then DR also clears receive error flags on STM32F1/F4. */
	uint8_t byte = (uint8_t)USART1->DR;
	uint8_t next = (uint8_t)(rx_head + 1U);
	if ((sr & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) ||
	    next == rx_tail) {
		rx_overruns++;
		return;
	}
	if (sr & USART_SR_RXNE) {
		rx_bytes[rx_head] = byte;
		__DMB();
		rx_head = next;
	}
}
#endif

int uart_device_init(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->tx_port);
	gpio_stm32_clock_enable(cfg->rx_port);
	gpio_stm32_pin_configure(cfg->tx_port, cfg->tx_pin, GPIO_STM32_AF_PP,
			GPIO_STM32_NOPULL, cfg->tx_af);
	gpio_stm32_pin_configure(cfg->rx_port, cfg->rx_pin, GPIO_STM32_AF_INPUT,
			GPIO_STM32_PULLUP, cfg->rx_af);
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
			     baud ? baud : (cfg->baud ? cfg->baud : CONFIG_USART_BAUD_RATE));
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

#define UART_POLL_TIMEOUT 100000U

static int uart_drain(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	const USART_TypeDef *uart = cfg->base;
	for (unsigned int i = 0; i < UART_POLL_TIMEOUT; ++i)
		if (uart->SR & USART_SR_TC)
			return 0;
	return -1;
}

const struct uart_api uart_api = {
	.drain = uart_drain,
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
	int c = console_cfg ? uart_stm32_poll_in(console_cfg->base) : -1;
	if (flag)
		*flag = c >= 0 ? TRUE : FALSE;
	return c >= 0 ? (char)c : 0;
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
	__DSB();
	uart->CR1 = 0;
	uart->BRR = (pclk_hz + baud / 2U) / baud;
	uart->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
#ifdef CONFIG_USART_IRQ_TRIGGER
	if (uart == USART1) {
		NVIC_DisableIRQ(USART1_IRQn);
		rx_tail = rx_head = 0;
		seen_overruns = rx_overruns = 0;
		(void)uart->SR;
		(void)uart->DR;
		NVIC_ClearPendingIRQ(USART1_IRQn);
		NVIC_SetPriority(USART1_IRQn, 6U);
		uart->CR1 |= USART_CR1_RXNEIE;
		NVIC_EnableIRQ(USART1_IRQn);
	}
#endif
	return 0;
}



static void uart_stm32_poll_out(const void *base, char c)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
	uint32_t timeout = UART_POLL_TIMEOUT;

	if (!uart)
		return;
	while (!(uart->SR & USART_SR_TXE)) {
		if (--timeout == 0U)
			return;
	}
	uart->DR = (uint8_t)c;
}

static int uart_stm32_poll_in(const void *base)
{
	USART_TypeDef *uart = (USART_TypeDef *)base;
#ifdef CONFIG_USART_IRQ_TRIGGER
	if (uart == USART1) {
		if (rx_overruns != seen_overruns) {
			seen_overruns = rx_overruns;
			rx_tail = rx_head;
			return UART_RX_ERROR;
		}
		uint8_t tail = rx_tail;
		if (tail == rx_head)
			return -1;
		__DMB();
		uint8_t c = rx_bytes[tail];
		__DMB();
		rx_tail = (uint8_t)(tail + 1U);
		return c;
	}
#endif
	if (!uart || !(uart->SR & USART_SR_RXNE))
		return -1;
	return (int)(uart->DR & 0xFFU);
}
