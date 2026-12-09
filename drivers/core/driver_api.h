/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Driver API tables used with the device model.  Each driver exposes one of
 * these structs through struct device.api; callers use device_get_binding()
 * followed by a cast to the matching type.
 */

#ifndef __DRIVER_API_H__
#define __DRIVER_API_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct gpio_api {
	int (*configure)(const void *port, uint8_t pin, uint8_t mode,
			 uint8_t cnf);
	void (*set)(const void *port, uint8_t pin, int value);
	int (*get)(const void *port, uint8_t pin);
};

struct uart_api {
	int (*init)(uint32_t baud);
	void (*putc)(char c);
	int (*getc)(void);
};

struct spi_api {
	int (*init)(uint32_t prescaler);
	uint8_t (*transfer)(uint8_t tx);
};

struct i2c_api {
	int (*write)(uint8_t addr, const uint8_t *buf, size_t len);
	int (*read)(uint8_t addr, uint8_t *buf, size_t len);
};

struct flash_api {
	int (*init)(void);
	uint32_t (*jedec_id)(void);
	int (*read)(uint32_t addr, void *buf, size_t len);
	int (*write)(uint32_t addr, const void *buf, size_t len);
	int (*erase_sector)(uint32_t addr);
};

struct block_api {
	uint32_t block_size;
	uint32_t block_count;
	int (*read)(uint32_t block, void *buf, uint32_t count);
	int (*write)(uint32_t block, const void *buf, uint32_t count);
	int (*erase)(uint32_t block, uint32_t count);
};

struct led_api {
	int (*set)(int on);
	int (*get)(void);
};

struct key_api {
	int (*pressed)(void);
};

struct nrf24_api {
	int (*init)(void);
	int (*write_reg)(uint8_t reg, const uint8_t *data, size_t len);
	int (*read_reg)(uint8_t reg, uint8_t *data, size_t len);
	int (*send)(const void *data, size_t len);
	int (*recv)(void *data, size_t len);
};

struct display_api {
	int (*init)(void);
	void (*fill)(uint16_t color);
	void (*draw_pixel)(uint16_t x, uint16_t y, uint16_t color);
};

struct touch_api {
	int (*init)(void);
	int (*read)(uint16_t *x, uint16_t *y, uint16_t *pressure);
};

#ifdef __cplusplus
}
#endif

#endif /* __DRIVER_API_H__ */
