/*
 * Winbond W25Q64 SPI NOR flash on SPI2 / CS PB12.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include "spi_f1.h"
#include <string.h>

#define W25Q_CMD_WRITE_ENABLE 0x06
#define W25Q_CMD_READ_STATUS1 0x05
#define W25Q_CMD_READ_DATA 0x03
#define W25Q_CMD_PAGE_PROGRAM 0x02
#define W25Q_CMD_SECTOR_ERASE 0x20
#define W25Q_CMD_JEDEC_ID 0x9F
#define W25Q_STATUS_BUSY 0x01

#define W25Q_PAGE_SIZE 256U
#define W25Q_SECTOR_SIZE 4096U
#define W25Q_SIZE BOARD_FLASH_SIZE

static uint32_t w25q_jedec_id(void);

static void cs(int level)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio->set(BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN, level ? 0 : 1);
}

static uint8_t read_status(void)
{
	cs(1);
	spi2_bus_transfer(W25Q_CMD_READ_STATUS1);
	uint8_t status = spi2_bus_transfer(0xFF);
	cs(0);
	return status;
}

static int wait_ready(void)
{
	for (uint32_t i = 0; i < 1000000U; i++) {
		if (!(read_status() & W25Q_STATUS_BUSY))
			return 0;
	}
	return -1;
}

static void write_enable(void)
{
	cs(1);
	spi2_bus_transfer(W25Q_CMD_WRITE_ENABLE);
	cs(0);
}

static int w25q_init(void)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio_f1_clock_enable(BOARD_FLASH_CS_PORT);
	gpio->configure(BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN,
			GPIO_F1_OUT_50MHZ, GPIO_F1_CNF_PP);
	gpio->set(BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN, 1);
	spi2_bus_init();
	return w25q_jedec_id() == 0xEF4017U ? 0 : -1;
}

static uint32_t w25q_jedec_id(void)
{
	cs(1);
	spi2_bus_transfer(W25Q_CMD_JEDEC_ID);
	uint32_t id = (uint32_t)spi2_bus_transfer(0xFF) << 16;
	id |= (uint32_t)spi2_bus_transfer(0xFF) << 8;
	id |= spi2_bus_transfer(0xFF);
	cs(0);
	return id;
}

static int w25q_read(uint32_t addr, void *buf, size_t len)
{
	if (addr >= W25Q_SIZE || addr + len > W25Q_SIZE)
		return -1;
	cs(1);
	spi2_bus_transfer(W25Q_CMD_READ_DATA);
	spi2_bus_transfer((uint8_t)(addr >> 16));
	spi2_bus_transfer((uint8_t)(addr >> 8));
	spi2_bus_transfer((uint8_t)addr);
	uint8_t *p = buf;
	for (size_t i = 0; i < len; i++)
		p[i] = spi2_bus_transfer(0xFF);
	cs(0);
	return 0;
}

static int w25q_write(uint32_t addr, const void *buf, size_t len)
{
	const uint8_t *p = buf;
	if (addr >= W25Q_SIZE || addr + len > W25Q_SIZE)
		return -1;
	while (len) {
		uint32_t page_left = W25Q_PAGE_SIZE - (addr % W25Q_PAGE_SIZE);
		size_t chunk = len < page_left ? len : page_left;
		if (wait_ready() != 0)
			return -1;
		write_enable();
		cs(1);
		spi2_bus_transfer(W25Q_CMD_PAGE_PROGRAM);
		spi2_bus_transfer((uint8_t)(addr >> 16));
		spi2_bus_transfer((uint8_t)(addr >> 8));
		spi2_bus_transfer((uint8_t)addr);
		for (size_t i = 0; i < chunk; i++)
			spi2_bus_transfer(p[i]);
		cs(0);
		addr += chunk;
		p += chunk;
		len -= chunk;
	}
	return wait_ready();
}

static int w25q_erase_sector(uint32_t addr)
{
	if (addr >= W25Q_SIZE)
		return -1;
	if (wait_ready() != 0)
		return -1;
	write_enable();
	cs(1);
	spi2_bus_transfer(W25Q_CMD_SECTOR_ERASE);
	spi2_bus_transfer((uint8_t)(addr >> 16));
	spi2_bus_transfer((uint8_t)(addr >> 8));
	spi2_bus_transfer((uint8_t)addr);
	cs(0);
	return wait_ready();
}

static const struct flash_api w25q_api = {
	.init = w25q_init,
	.jedec_id = w25q_jedec_id,
	.read = w25q_read,
	.write = w25q_write,
	.erase_sector = w25q_erase_sector,
};

static int blk_read(uint32_t block, void *buf, uint32_t count)
{
	return w25q_read(block * W25Q_SECTOR_SIZE, buf,
			 count * W25Q_SECTOR_SIZE);
}

static int blk_write(uint32_t block, const void *buf, uint32_t count)
{
	return w25q_write(block * W25Q_SECTOR_SIZE, buf,
			  count * W25Q_SECTOR_SIZE);
}

static int blk_erase(uint32_t block, uint32_t count)
{
	for (uint32_t i = 0; i < count; i++) {
		if (w25q_erase_sector((block + i) * W25Q_SECTOR_SIZE) != 0)
			return -1;
	}
	return 0;
}

static const struct block_api w25q_block_api = {
	.block_size = W25Q_SECTOR_SIZE,
	.block_count = W25Q_SIZE / W25Q_SECTOR_SIZE,
	.read = blk_read,
	.write = blk_write,
	.erase = blk_erase,
};

static int w25q_dev_init(const struct device *dev)
{
	(void)dev;
	return w25q_init();
}

DEVICE_DEFINE(w25q64, "z100mini-w25q64", w25q_dev_init, NULL, NULL, &w25q_api,
	      DEVICE_INIT_PRE_KERNEL);
DEVICE_DEFINE(w25q64_block, "z100mini-flash", NULL, NULL, NULL,
	      &w25q_block_api, DEVICE_INIT_PRE_KERNEL);
