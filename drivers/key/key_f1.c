/*
 * Z100 Mini keys: KEY0 PE4, KEY1 PE3 (active low), WK_UP PA0 (active high).
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"

struct key_cfg {
	GPIO_TypeDef *port;
	uint8_t pin;
	uint8_t active_low;
};

static const struct key_cfg key0_cfg = {
	.port = BOARD_KEY0_PORT, .pin = BOARD_KEY0_PIN, .active_low = 1,
};
static const struct key_cfg key1_cfg = {
	.port = BOARD_KEY1_PORT, .pin = BOARD_KEY1_PIN, .active_low = 1,
};
static const struct key_cfg key_up_cfg = {
	.port = BOARD_KEY_UP_PORT, .pin = BOARD_KEY_UP_PIN, .active_low = 0,
};

static int key_init(const struct device *dev)
{
	const struct key_cfg *cfg = dev->config;
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio_f1_clock_enable(cfg->port);
	gpio->configure(cfg->port, cfg->pin, GPIO_F1_INPUT, GPIO_F1_CNF_PULL);
	/* Pull-up for active-low keys, pull-down for WK_UP. */
	gpio->set(cfg->port, cfg->pin, cfg->active_low ? 1 : 0);
	return 0;
}

static int key_pressed(const struct key_cfg *cfg)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	int level = gpio->get(cfg->port, cfg->pin);
	return cfg->active_low ? !level : level;
}

static int key0_pressed(void) { return key_pressed(&key0_cfg); }
static int key1_pressed(void) { return key_pressed(&key1_cfg); }
static int key_up_pressed(void) { return key_pressed(&key_up_cfg); }

static const struct key_api key0_api = { .pressed = key0_pressed };
static const struct key_api key1_api = { .pressed = key1_pressed };
static const struct key_api key_up_api = { .pressed = key_up_pressed };

DEVICE_DEFINE(key0, "z100mini-key0", key_init, &key0_cfg, NULL, &key0_api,
	      DEVICE_INIT_POST_KERNEL);
DEVICE_DEFINE(key1, "z100mini-key1", key_init, &key1_cfg, NULL, &key1_api,
	      DEVICE_INIT_POST_KERNEL);
DEVICE_DEFINE(key_up, "z100mini-key-up", key_init, &key_up_cfg, NULL,
	      &key_up_api, DEVICE_INIT_POST_KERNEL);
