/*
 * Bit-banged I2C1 for the Z100 Mini 24C02 EEPROM.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include "i2c_f1.h"

static const struct gpio_api *gpio_dev_api(void)
{
	return (const struct gpio_api *)device_get_binding("gpio")->api;
}

static void i2c_delay(void)
{
	for (volatile int i = 0; i < 18; i++)
		;
}

static void scl(int level)
{
	gpio_dev_api()->set(BOARD_EEPROM_SCL_PORT, BOARD_EEPROM_SCL_PIN, level);
}

static void sda(int level)
{
	gpio_dev_api()->set(BOARD_EEPROM_SDA_PORT, BOARD_EEPROM_SDA_PIN, level);
}

static int sda_read(void)
{
	return gpio_dev_api()->get(BOARD_EEPROM_SDA_PORT,
				   BOARD_EEPROM_SDA_PIN);
}

static void i2c_start(void)
{
	sda(1);
	scl(1);
	i2c_delay();
	sda(0);
	i2c_delay();
	scl(0);
}

static void i2c_stop(void)
{
	sda(0);
	i2c_delay();
	scl(1);
	i2c_delay();
	sda(1);
	i2c_delay();
}

static int i2c_write_byte(uint8_t byte)
{
	for (int i = 7; i >= 0; i--) {
		sda((byte >> i) & 1U);
		i2c_delay();
		scl(1);
		i2c_delay();
		scl(0);
	}
	sda(1);
	i2c_delay();
	scl(1);
	i2c_delay();
	int ack = sda_read() == 0;
	scl(0);
	return ack ? 0 : -1;
}

static uint8_t i2c_read_byte(int ack)
{
	uint8_t value = 0;
	sda(1);
	for (int i = 7; i >= 0; i--) {
		scl(1);
		i2c_delay();
		value = (uint8_t)((value << 1) | (sda_read() ? 1U : 0U));
		scl(0);
		i2c_delay();
	}
	sda(ack ? 0 : 1);
	i2c_delay();
	scl(1);
	i2c_delay();
	scl(0);
	sda(1);
	return value;
}

int i2c1_init(void)
{
	gpio_f1_clock_enable(BOARD_EEPROM_SCL_PORT);
	gpio_f1_clock_enable(BOARD_EEPROM_SDA_PORT);
	gpio_dev_api()->configure(BOARD_EEPROM_SCL_PORT, BOARD_EEPROM_SCL_PIN,
				  GPIO_F1_OUT_50MHZ, GPIO_F1_CNF_OD);
	gpio_dev_api()->configure(BOARD_EEPROM_SDA_PORT, BOARD_EEPROM_SDA_PIN,
				  GPIO_F1_OUT_50MHZ, GPIO_F1_CNF_OD);
	scl(1);
	sda(1);
	return 0;
}

int i2c1_write(uint8_t addr, const uint8_t *buf, size_t len)
{
	i2c_start();
	if (i2c_write_byte((uint8_t)(addr << 1)) != 0) {
		i2c_stop();
		return -1;
	}
	for (size_t i = 0; i < len; i++) {
		if (i2c_write_byte(buf[i]) != 0) {
			i2c_stop();
			return -1;
		}
	}
	i2c_stop();
	return 0;
}

int i2c1_read(uint8_t addr, uint8_t *buf, size_t len)
{
	i2c_start();
	if (i2c_write_byte((uint8_t)((addr << 1) | 1U)) != 0) {
		i2c_stop();
		return -1;
	}
	for (size_t i = 0; i < len; i++)
		buf[i] = i2c_read_byte(i + 1 < len);
	i2c_stop();
	return 0;
}

static int i2c_api_write(uint8_t addr, const uint8_t *buf, size_t len)
{
	return i2c1_write(addr, buf, len);
}

static int i2c_api_read(uint8_t addr, uint8_t *buf, size_t len)
{
	return i2c1_read(addr, buf, len);
}

static const struct i2c_api i2c1_api = {
	.write = i2c_api_write,
	.read = i2c_api_read,
};

static int i2c1_dev_init(const struct device *dev)
{
	(void)dev;
	return i2c1_init();
}

DEVICE_DEFINE(i2c1, "z100mini-i2c1", i2c1_dev_init, NULL, NULL, &i2c1_api,
	      DEVICE_INIT_PRE_KERNEL);
