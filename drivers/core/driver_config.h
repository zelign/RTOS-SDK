/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Board-provided configuration records for portable drivers.  Board files own
 * the pin/base-address data; driver implementations only consume these records.
 */

#ifndef __DRIVER_CONFIG_H__
#define __DRIVER_CONFIG_H__

#include <stdint.h>

struct led_config {
	const void *port;
	uint8_t pin;
	uint8_t active_low;
};

struct key_config {
	const void *port;
	uint8_t pin;
	uint8_t active_low;
	uint8_t pull_up;
};

struct uart_config {
	const void *base;
	const void *tx_port;
	uint8_t tx_pin;
	uint8_t tx_af;
	const void *rx_port;
	uint8_t rx_pin;
	uint8_t rx_af;
	uint32_t pclk_hz;
	uint32_t baud;
};

struct spi_config {
	const void *base;
	const void *sck_port;
	uint8_t sck_pin;
	uint8_t sck_af;
	const void *miso_port;
	uint8_t miso_pin;
	uint8_t miso_af;
	const void *mosi_port;
	uint8_t mosi_pin;
	uint8_t mosi_af;
	uint32_t prescaler;
	uint32_t clock_hz;
};

struct flash_config {
	const char *spi_name;
	const void *cs_port;
	uint8_t cs_pin;
	uint32_t jedec_id;
	uint32_t size;
	uint32_t sector_size;
};

struct i2c_config {
	const void *scl_port;
	uint8_t scl_pin;
	const void *sda_port;
	uint8_t sda_pin;
	uint32_t delay_loops;
};

struct eeprom_config {
	const char *i2c_name;
	uint8_t addr;
	uint16_t size;
};

struct sdio_config {
	const void *base;
	const void *d0_port;
	uint8_t d0_pin;
	const void *d1_port;
	uint8_t d1_pin;
	const void *d2_port;
	uint8_t d2_pin;
	const void *d3_port;
	uint8_t d3_pin;
	const void *ck_port;
	uint8_t ck_pin;
	const void *cmd_port;
	uint8_t cmd_pin;
	uint8_t af;
};

struct nrf24_config {
	const char *spi_name;
	const void *cs_port;
	uint8_t cs_pin;
	const void *ce_port;
	uint8_t ce_pin;
	const void *irq_port;
	uint8_t irq_pin;
};

struct lcd_config {
	uint32_t cmd_addr;
	uint32_t data_addr;
	const void *bl_port;
	uint8_t bl_pin;
	uint32_t bcr;
	uint32_t btr;
	void (*pins_init)(void);
};

struct touch_config {
	const void *sck_port;
	uint8_t sck_pin;
	const void *miso_port;
	uint8_t miso_pin;
	const void *mosi_port;
	uint8_t mosi_pin;
	const void *cs_port;
	uint8_t cs_pin;
	const void *pen_port;
	uint8_t pen_pin;
};

struct rtc_config {
	const void *base;
};

struct usb_dc_config {
	const void *base;
};

struct wwdg_config {
	const void *base;
	uint32_t pclk_hz;
};

struct adc_config {
	const void *base;
	uint32_t pclk_hz;
};

#endif /* __DRIVER_CONFIG_H__ */
