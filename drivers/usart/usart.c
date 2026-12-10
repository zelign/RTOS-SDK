/*
 * Portable UART driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "usart.h"
#include "soc.h"
#include "system.h"

static const struct uart_config *console_cfg;

int uart_device_init(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	soc_gpio_clock_enable(cfg->tx_port);
	soc_gpio_clock_enable(cfg->rx_port);
	soc_gpio_config(cfg->tx_port, cfg->tx_pin, SOC_GPIO_AF_PP,
			SOC_GPIO_NOPULL, cfg->tx_af);
	soc_gpio_config(cfg->rx_port, cfg->rx_pin, SOC_GPIO_AF_INPUT,
			SOC_GPIO_NOPULL, cfg->rx_af);
	int ret = soc_uart_init(cfg->base, cfg->pclk_hz,
				cfg->baud ? cfg->baud : CONFIG_USART_BAUD_RATE);
	if (ret == 0 && !console_cfg)
		console_cfg = cfg;
	return ret;
}

static int uart_init_api(const struct device *dev, uint32_t baud)
{
	const struct uart_config *cfg = dev->config;
	return soc_uart_init(cfg->base, cfg->pclk_hz,
			     baud ? baud : cfg->baud);
}

static void uart_putc_api(const struct device *dev, char c)
{
	const struct uart_config *cfg = dev->config;
	soc_uart_putc(cfg->base, c);
}

static int uart_getc_api(const struct device *dev)
{
	const struct uart_config *cfg = dev->config;
	return soc_uart_getc(cfg->base);
}

const struct uart_api uart_api = {
	.init = uart_init_api,
	.putc = uart_putc_api,
	.getc = uart_getc_api,
};

void putc_usart1(char c)
{
	if (console_cfg)
		soc_uart_putc(console_cfg->base, c);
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
	return console_cfg ? (char)soc_uart_getc(console_cfg->base) : 0;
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
