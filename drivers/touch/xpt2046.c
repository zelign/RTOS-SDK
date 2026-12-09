/*
 * XPT2046 resistive touch controller (bit-banged SPI).
 *
 * Z100 Mini wiring from the schematic:
 *   T_SCK PB1, T_MISO PB2, T_MOSI PF9, T_CS PF11, T_PEN PF10.
 *
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"

static const struct gpio_api *gpio_api(void)
{
	return (const struct gpio_api *)device_get_binding("gpio")->api;
}

static void touch_delay(void)
{
	for (volatile int i = 0; i < 8; i++)
		;
}

static void cs(int level)
{
	gpio_api()->set(BOARD_TOUCH_CS_PORT, BOARD_TOUCH_CS_PIN, level ? 0 : 1);
}

static void sck(int level)
{
	gpio_api()->set(BOARD_TOUCH_SCK_PORT, BOARD_TOUCH_SCK_PIN, level);
}

static void mosi(int level)
{
	gpio_api()->set(BOARD_TOUCH_MOSI_PORT, BOARD_TOUCH_MOSI_PIN, level);
}

static int miso(void)
{
	return gpio_api()->get(BOARD_TOUCH_MISO_PORT, BOARD_TOUCH_MISO_PIN);
}

static uint16_t xpt_transfer(uint8_t cmd)
{
	uint16_t value = 0;
	/* Command byte (MSB first) */
	for (int i = 7; i >= 0; i--) {
		mosi((cmd >> i) & 1U);
		touch_delay();
		sck(1);
		touch_delay();
		sck(0);
	}
	/* 12-bit conversion result */
	for (int i = 0; i < 12; i++) {
		sck(1);
		touch_delay();
		value = (uint16_t)((value << 1) | (miso() ? 1U : 0U));
		sck(0);
		touch_delay();
	}
	return value;
}

static int touch_init(void)
{
	gpio_f1_clock_enable(BOARD_TOUCH_SCK_PORT);
	gpio_f1_clock_enable(BOARD_TOUCH_MISO_PORT);
	gpio_f1_clock_enable(BOARD_TOUCH_MOSI_PORT);
	gpio_f1_clock_enable(BOARD_TOUCH_CS_PORT);
	gpio_f1_clock_enable(BOARD_TOUCH_PEN_PORT);

	gpio_api()->configure(BOARD_TOUCH_SCK_PORT, BOARD_TOUCH_SCK_PIN,
			      GPIO_F1_OUT_2MHZ, GPIO_F1_CNF_PP);
	gpio_api()->configure(BOARD_TOUCH_MOSI_PORT, BOARD_TOUCH_MOSI_PIN,
			      GPIO_F1_OUT_2MHZ, GPIO_F1_CNF_PP);
	gpio_api()->configure(BOARD_TOUCH_CS_PORT, BOARD_TOUCH_CS_PIN,
			      GPIO_F1_OUT_2MHZ, GPIO_F1_CNF_PP);
	gpio_api()->configure(BOARD_TOUCH_MISO_PORT, BOARD_TOUCH_MISO_PIN,
			      GPIO_F1_INPUT, GPIO_F1_CNF_FLOAT);
	gpio_api()->configure(BOARD_TOUCH_PEN_PORT, BOARD_TOUCH_PEN_PIN,
			      GPIO_F1_INPUT, GPIO_F1_CNF_PULL);
	gpio_api()->set(BOARD_TOUCH_PEN_PORT, BOARD_TOUCH_PEN_PIN, 1);
	cs(0);
	sck(0);
	return 0;
}

static int touch_read(uint16_t *x, uint16_t *y, uint16_t *pressure)
{
	if (!x || !y)
		return -1;
	cs(1);
	uint16_t raw_x = xpt_transfer(0x90);
	uint16_t raw_y = xpt_transfer(0xD0);
	uint16_t raw_p = xpt_transfer(0xB0);
	cs(0);
	*x = raw_x;
	*y = raw_y;
	if (pressure)
		*pressure = raw_p;
	return 0;
}

static const struct touch_api touch_api = {
	.init = touch_init,
	.read = touch_read,
};

static int touch_dev_init(const struct device *dev)
{
	(void)dev;
	return touch_init();
}

DEVICE_DEFINE(touch, "z100mini-touch", touch_dev_init, NULL, NULL, &touch_api,
	      DEVICE_INIT_POST_KERNEL);
