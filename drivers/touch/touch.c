/*
 * Portable XPT2046 resistive touch driver (bit-banged SPI).
 * SPDX-License-Identifier: MIT
 */
#include "touch.h"
#include "soc.h"

#include "gpio.h"
static void delay(void)
{
	for (volatile int i = 0; i < 8; i++)
		;
}
static void cs(const struct touch_config *c, int v)
{
	gpio_stm32_pin_set(c->cs_port, c->cs_pin, v ? 0 : 1);
}
static void sck(const struct touch_config *c, int v)
{
	gpio_stm32_pin_set(c->sck_port, c->sck_pin, v);
}
static void mosi(const struct touch_config *c, int v)
{
	gpio_stm32_pin_set(c->mosi_port, c->mosi_pin, v);
}
static int miso(const struct touch_config *c)
{
	return gpio_stm32_pin_get(c->miso_port, c->miso_pin);
}

static uint16_t xfer(const struct touch_config *c, uint8_t cmd)
{
	uint16_t v = 0;
	for (int i = 7; i >= 0; i--) {
		mosi(c, (cmd >> i) & 1U); delay();
		sck(c, 1); delay(); sck(c, 0);
	}
	for (int i = 0; i < 12; i++) {
		sck(c, 1); delay();
		v = (uint16_t)((v << 1) | (miso(c) ? 1U : 0U));
		sck(c, 0); delay();
	}
	return v;
}

int touch_device_init(const struct device *dev)
{
	const struct touch_config *c = dev->config;
	gpio_stm32_clock_enable(c->sck_port);
	gpio_stm32_clock_enable(c->miso_port);
	gpio_stm32_clock_enable(c->mosi_port);
	gpio_stm32_clock_enable(c->cs_port);
	gpio_stm32_clock_enable(c->pen_port);
	gpio_stm32_pin_configure(c->sck_port, c->sck_pin, GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_configure(c->mosi_port, c->mosi_pin, GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_configure(c->cs_port, c->cs_pin, GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_configure(c->miso_port, c->miso_pin, GPIO_STM32_INPUT, GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_configure(c->pen_port, c->pen_pin, GPIO_STM32_INPUT, GPIO_STM32_PULLUP, 0);
	cs(c, 0); sck(c, 0);
	return 0;
}

static int touch_init_api(const struct device *dev)
{
	return touch_device_init(dev);
}

static int touch_read(const struct device *dev, uint16_t *x, uint16_t *y,
		      uint16_t *pressure)
{
	const struct touch_config *c = dev->config;
	if (!x || !y)
		return -1;
	cs(c, 1);
	uint16_t rx = xfer(c, 0x90);
	uint16_t ry = xfer(c, 0xD0);
	uint16_t rp = xfer(c, 0xB0);
	cs(c, 0);
	*x = rx; *y = ry;
	if (pressure) *pressure = rp;
	return 0;
}

const struct touch_api touch_api = {
	.init = touch_init_api,
	.read = touch_read,
};
