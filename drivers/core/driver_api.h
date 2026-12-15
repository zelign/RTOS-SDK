/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Driver API tables used with the device model.  Every callback receives the
 * device instance so the same driver implementation can serve multiple
 * instances and multiple boards.
 */

#ifndef __DRIVER_API_H__
#define __DRIVER_API_H__

#include <stddef.h>
#include <stdint.h>

struct device;

#ifdef __cplusplus
extern "C" {
#endif

struct gpio_api {
	int (*configure)(const struct device *dev, const void *port, uint8_t pin,
			 int mode, int pull, uint8_t af);
	void (*set)(const struct device *dev, const void *port, uint8_t pin,
		    int value);
	int (*get)(const struct device *dev, const void *port, uint8_t pin);
};

/* getc returns a byte, -1 if empty, or UART_RX_ERROR if bytes were lost. */
#define UART_RX_ERROR (-2)
struct uart_api {
	int (*init)(const struct device *dev, uint32_t baud);
	void (*putc)(const struct device *dev, char c);
	int (*getc)(const struct device *dev);
	int (*drain)(const struct device *dev);
};

enum spi_flags {
	SPI_FLAG_CPOL = 1,
	SPI_FLAG_CPHA = 2,
	SPI_FLAG_LSB = 4,
};

struct spi_api {
	int (*init)(const struct device *dev, uint32_t prescaler);
	int (*transfer)(const struct device *dev, uint8_t tx, uint8_t *rx);
	int (*configure)(const struct device *dev, uint32_t prescaler, unsigned int flags);
};

struct i2c_api {
	int (*write)(const struct device *dev, uint8_t addr, const uint8_t *buf,
		     size_t len);
	int (*read)(const struct device *dev, uint8_t addr, uint8_t *buf,
		    size_t len);
	int (*write_read)(const struct device *dev, uint8_t addr,
			  const uint8_t *tx, size_t tx_len, uint8_t *rx, size_t rx_len);
};

struct flash_api {
	int (*init)(const struct device *dev);
	uint32_t (*jedec_id)(const struct device *dev);
	int (*read)(const struct device *dev, uint32_t addr, void *buf,
		    size_t len);
	int (*write)(const struct device *dev, uint32_t addr, const void *buf,
		     size_t len);
	int (*erase_sector)(const struct device *dev, uint32_t addr);
	int (*exchange)(const struct device *dev, uint8_t *data, size_t len);
};

struct block_api {
	int (*get_geometry)(const struct device *dev, uint32_t *block_size,
			    uint32_t *block_count);
	int (*read)(const struct device *dev, uint32_t block, void *buf,
		    uint32_t count);
	int (*write)(const struct device *dev, uint32_t block,
		     const void *buf, uint32_t count);
	int (*erase)(const struct device *dev, uint32_t block,
		     uint32_t count);
};

struct led_api {
	int (*set)(const struct device *dev, int on);
	int (*get)(const struct device *dev);
};

struct key_api {
	int (*pressed)(const struct device *dev);
};

struct nrf24_api {
	int (*init)(const struct device *dev);
	int (*write_reg)(const struct device *dev, uint8_t reg,
			 const uint8_t *data, size_t len);
	int (*read_reg)(const struct device *dev, uint8_t reg, uint8_t *data,
			size_t len);
	int (*send)(const struct device *dev, const void *data, size_t len);
	int (*recv)(const struct device *dev, void *data, size_t len);
};

struct display_api {
	int (*init)(const struct device *dev);
	void (*fill)(const struct device *dev, uint16_t color);
	void (*draw_pixel)(const struct device *dev, uint16_t x, uint16_t y,
			   uint16_t color);
};

struct touch_api {
	int (*init)(const struct device *dev);
	int (*read)(const struct device *dev, uint16_t *x, uint16_t *y,
		    uint16_t *pressure);
};

struct rtc_api {
	int (*init)(const struct device *dev);
	uint32_t (*get)(const struct device *dev);
	void (*set)(const struct device *dev, uint32_t value);
};

struct usb_dc_api {
	int (*init)(const struct device *dev);
	void (*deinit)(const struct device *dev);
};

struct wwdg_api {
	int (*start)(const struct device *dev, uint32_t counter, uint32_t window);
	int (*feed)(const struct device *dev, uint32_t counter);
	uint32_t (*get)(const struct device *dev);
};

struct adc_api {
	int (*init)(const struct device *dev);
	int (*read)(const struct device *dev, uint8_t channel, uint16_t *value);
};

#ifdef __cplusplus
}
#endif

#endif /* __DRIVER_API_H__ */
