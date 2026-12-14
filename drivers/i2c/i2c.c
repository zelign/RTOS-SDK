/*
 * Portable bit-banged I2C driver.
 * SPDX-License-Identifier: MIT
 */
#include "i2c.h"
#include "soc.h"

#include "gpio.h"
#include "clock.h"
static void i2c_delay(const struct i2c_config *cfg)
{
	for (volatile uint32_t i = 0; i < cfg->delay_loops; i++)
		;
}

static void scl(const struct i2c_config *cfg, int v)
{
	gpio_stm32_pin_set(cfg->scl_port, cfg->scl_pin, v);
}
static void sda(const struct i2c_config *cfg, int v)
{
	gpio_stm32_pin_set(cfg->sda_port, cfg->sda_pin, v);
}
static int sda_get(const struct i2c_config *cfg)
{
	return gpio_stm32_pin_get(cfg->sda_port, cfg->sda_pin);
}

static void i2c_start(const struct i2c_config *cfg)
{
	sda(cfg, 1); scl(cfg, 1); i2c_delay(cfg);
	sda(cfg, 0); i2c_delay(cfg); scl(cfg, 0);
}

static void i2c_stop(const struct i2c_config *cfg)
{
	sda(cfg, 0); i2c_delay(cfg); scl(cfg, 1); i2c_delay(cfg);
	sda(cfg, 1); i2c_delay(cfg);
}

static int write_byte(const struct i2c_config *cfg, uint8_t b)
{
	for (int i = 7; i >= 0; i--) {
		sda(cfg, (b >> i) & 1U); i2c_delay(cfg);
		scl(cfg, 1); i2c_delay(cfg); scl(cfg, 0);
	}
	sda(cfg, 1); i2c_delay(cfg); scl(cfg, 1); i2c_delay(cfg);
	int ack = sda_get(cfg) == 0;
	scl(cfg, 0);
	return ack ? 0 : -1;
}

static uint8_t read_byte(const struct i2c_config *cfg, int ack)
{
	uint8_t v = 0;
	sda(cfg, 1);
	for (int i = 7; i >= 0; i--) {
		scl(cfg, 1); i2c_delay(cfg);
		v = (uint8_t)((v << 1) | (sda_get(cfg) ? 1U : 0U));
		scl(cfg, 0); i2c_delay(cfg);
	}
	sda(cfg, ack ? 0 : 1); i2c_delay(cfg);
	scl(cfg, 1); i2c_delay(cfg); scl(cfg, 0); sda(cfg, 1);
	return v;
}

int i2c_device_init(const struct device *dev)
{
	const struct i2c_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->scl_port);
	gpio_stm32_clock_enable(cfg->sda_port);
	gpio_stm32_pin_configure(cfg->scl_port, cfg->scl_pin, GPIO_STM32_OUTPUT_OD,
			GPIO_STM32_PULLUP, 0);
	gpio_stm32_pin_configure(cfg->sda_port, cfg->sda_pin, GPIO_STM32_OUTPUT_OD,
			GPIO_STM32_PULLUP, 0);
	scl(cfg, 1); sda(cfg, 1);
	return 0;
}

static int i2c_read(const struct device *dev, uint8_t addr, uint8_t *buf,
		    size_t len)
{
	const struct i2c_config *cfg = dev->config;
	i2c_start(cfg);
	if (write_byte(cfg, (uint8_t)((addr << 1) | 1U)) != 0) {
		i2c_stop(cfg);
		return -1;
	}
	for (size_t i = 0; i < len; i++)
		buf[i] = read_byte(cfg, i + 1 < len);
	i2c_stop(cfg);
	return 0;
}

static int i2c_write_read(const struct device *dev, uint8_t addr,
		     const uint8_t *buf, size_t len, uint8_t *rx, size_t rx_len)
{
	const struct i2c_config *cfg = dev->config;
	i2c_start(cfg);
	if (write_byte(cfg, (uint8_t)(addr << 1)) != 0) {
		i2c_stop(cfg);
		return -1;
	}
	for (size_t i = 0; i < len; i++) {
		if (write_byte(cfg, buf[i]) != 0) {
			i2c_stop(cfg);
			return -1;
		}
	}
	/* A register read needs a repeated START with no intervening STOP. */
	if (rx_len)
		return i2c_read(dev, addr, rx, rx_len);
	i2c_stop(cfg);
	return 0;
}

static int i2c_write(const struct device *dev, uint8_t addr,
		     const uint8_t *buf, size_t len)
{
	return i2c_write_read(dev, addr, buf, len, NULL, 0);
}

const struct i2c_api i2c_api = {
	.write_read = i2c_write_read,
	.write = i2c_write,
	.read = i2c_read,
};

int eeprom_device_init(const struct device *dev)
{
	(void)dev;
	return 0;
}

int eeprom_read(const struct device *dev, uint16_t offset, void *buf,
		size_t len)
{
	const struct eeprom_config *cfg = dev->config;
	const struct device *i2c = device_get_binding(cfg->i2c_name);
	if (!i2c || offset >= cfg->size || offset + len > cfg->size)
		return -1;
	uint8_t a = (uint8_t)offset;
	const struct i2c_api *api = (const struct i2c_api *)i2c->api;
	if (api->write(i2c, cfg->addr, &a, 1) != 0)
		return -1;
	return api->read(i2c, cfg->addr, buf, len);
}

int eeprom_write(const struct device *dev, uint16_t offset, const void *buf,
		 size_t len)
{
	const struct eeprom_config *cfg = dev->config;
	const struct device *i2c = device_get_binding(cfg->i2c_name);
	const uint8_t *p = buf;
	if (!i2c || offset >= cfg->size || offset + len > cfg->size)
		return -1;
	const struct i2c_api *api = (const struct i2c_api *)i2c->api;
	while (len) {
		uint32_t left = 8U - (offset % 8U);
		size_t chunk = len < left ? len : left;
		uint8_t data[9];
		data[0] = (uint8_t)offset;
		for (size_t i = 0; i < chunk; i++)
			data[1 + i] = p[i];
		if (api->write(i2c, cfg->addr, data, chunk + 1) != 0)
			return -1;
		clock_delay_us(5000);
		offset += chunk;
		p += chunk;
		len -= chunk;
	}
	return 0;
}
