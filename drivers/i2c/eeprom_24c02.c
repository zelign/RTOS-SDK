/*
 * 24C02 I2C EEPROM on the Z100 Mini.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "board_cfg.h"
#include "i2c_f1.h"
#include <string.h>

int eeprom_read(uint16_t offset, void *buf, size_t len)
{
	if (offset >= BOARD_EEPROM_SIZE || offset + len > BOARD_EEPROM_SIZE)
		return -1;
	uint8_t addr = (uint8_t)(offset & 0xFFU);
	if (i2c1_write(BOARD_EEPROM_ADDR, &addr, 1) != 0)
		return -1;
	return i2c1_read(BOARD_EEPROM_ADDR, buf, len);
}

int eeprom_write(uint16_t offset, const void *buf, size_t len)
{
	const uint8_t *p = buf;
	if (offset >= BOARD_EEPROM_SIZE || offset + len > BOARD_EEPROM_SIZE)
		return -1;
	while (len) {
		uint16_t page_left = 8U - (offset % 8U);
		size_t chunk = len < page_left ? len : page_left;
		uint8_t data[9];
		data[0] = (uint8_t)(offset & 0xFFU);
		memcpy(&data[1], p, chunk);
		if (i2c1_write(BOARD_EEPROM_ADDR, data, chunk + 1) != 0)
			return -1;
		for (volatile int i = 0; i < 200000; i++)
			;
		offset += chunk;
		p += chunk;
		len -= chunk;
	}
	return 0;
}

static int eeprom_init(const struct device *dev)
{
	(void)dev;
	return 0;
}

static const struct {
	int unused;
} eeprom_api = { 0 };

DEVICE_DEFINE(eeprom, "z100mini-eeprom", eeprom_init, NULL, NULL, &eeprom_api,
	      DEVICE_INIT_POST_KERNEL);
