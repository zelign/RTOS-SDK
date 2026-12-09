/*
 * Z100 Mini LEDs: DS0 PB5, DS1 PE5, active low.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"

struct led_cfg {
	GPIO_TypeDef *port;
	uint8_t pin;
	uint8_t active_low;
};

static const struct led_cfg led0_cfg = {
	.port = BOARD_LED0_PORT,
	.pin = BOARD_LED0_PIN,
	.active_low = BOARD_LED_ACTIVE_LOW,
};

static const struct led_cfg led1_cfg = {
	.port = BOARD_LED1_PORT,
	.pin = BOARD_LED1_PIN,
	.active_low = BOARD_LED_ACTIVE_LOW,
};

static int led_init(const struct device *dev)
{
	const struct led_cfg *cfg = dev->config;
	gpio_f1_clock_enable(cfg->port);
	const struct gpio_api *gpio =
		(const struct gpio_api *)device_get_binding("gpio")->api;
	gpio->configure(cfg->port, cfg->pin, GPIO_F1_OUT_2MHZ, GPIO_F1_CNF_PP);
	gpio->set(cfg->port, cfg->pin, cfg->active_low ? 1 : 0);
	return 0;
}

static void led_set(const struct led_cfg *cfg, int on)
{
	uint32_t level = cfg->active_low ? !on : !!on;
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio->set(cfg->port, cfg->pin, level);
}

static int led0_set_api(int on)
{
	led_set(&led0_cfg, on);
	return 0;
}

static int led1_set_api(int on)
{
	led_set(&led1_cfg, on);
	return 0;
}

static int led_get(const struct led_cfg *cfg)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	int level = gpio->get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

static int led0_get_api(void)
{
	return led_get(&led0_cfg);
}

static int led1_get_api(void)
{
	return led_get(&led1_cfg);
}

static const struct led_api led0_api = { .set = led0_set_api, .get = led0_get_api };
static const struct led_api led1_api = { .set = led1_set_api, .get = led1_get_api };

DEVICE_DEFINE(led0, "z100mini-led0", led_init, &led0_cfg, NULL, &led0_api,
	      DEVICE_INIT_POST_KERNEL);
DEVICE_DEFINE(led1, "z100mini-led1", led_init, &led1_cfg, NULL, &led1_api,
	      DEVICE_INIT_POST_KERNEL);
