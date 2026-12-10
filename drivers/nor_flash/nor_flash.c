/*
 * Portable SPI NOR flash driver (W25Q16/W25Q64 and compatible).
 * SPDX-License-Identifier: MIT
 */
#include "nor_flash.h"
#include "soc.h"
#include <string.h>

#include "gpio.h"
#define CMD_WRITE_ENABLE 0x06
#define CMD_READ_STATUS1 0x05
#define CMD_READ_DATA 0x03
#define CMD_PAGE_PROGRAM 0x02
#define CMD_SECTOR_ERASE 0x20
#define CMD_JEDEC_ID 0x9F
#define STATUS_BUSY 0x01
#define PAGE_SIZE 256U

static const struct spi_api *spi_of(const struct flash_config *cfg)
{
	const struct device *spi = device_get_binding(cfg->spi_name);
	return spi ? (const struct spi_api *)spi->api : NULL;
}

static void cs(const struct flash_config *cfg, int select)
{
	gpio_stm32_pin_set(cfg->cs_port, cfg->cs_pin, select ? 0 : 1);
}

static uint8_t read_status(const struct flash_config *cfg)
{
	const struct device *spi = device_get_binding(cfg->spi_name);
	const struct spi_api *api = spi_of(cfg);
	cs(cfg, 1);
	api->transfer(spi, CMD_READ_STATUS1);
	uint8_t v = api->transfer(spi, 0xFF);
	cs(cfg, 0);
	return v;
}

static int wait_ready(const struct flash_config *cfg)
{
	for (uint32_t i = 0; i < 1000000U; i++) {
		if (!(read_status(cfg) & STATUS_BUSY))
			return 0;
	}
	return -1;
}

static void write_enable(const struct flash_config *cfg)
{
	const struct device *spi = device_get_binding(cfg->spi_name);
	cs(cfg, 1);
	spi_of(cfg)->transfer(spi, CMD_WRITE_ENABLE);
	cs(cfg, 0);
}

int flash_device_init(const struct device *dev)
{
	const struct flash_config *cfg = dev->config;
	flash_block_api.block_count = cfg->size / cfg->sector_size;
	gpio_stm32_clock_enable(cfg->cs_port);
	gpio_stm32_pin_configure(cfg->cs_port, cfg->cs_pin, GPIO_STM32_OUTPUT_PP,
			GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_set(cfg->cs_port, cfg->cs_pin, 1);
	return 0;
}

static uint32_t flash_jedec(const struct device *dev)
{
	const struct flash_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	if (!spi)
		return 0;
	cs(cfg, 1);
	spi_of(cfg)->transfer(spi, CMD_JEDEC_ID);
	uint32_t id = (uint32_t)spi_of(cfg)->transfer(spi, 0xFF) << 16;
	id |= (uint32_t)spi_of(cfg)->transfer(spi, 0xFF) << 8;
	id |= spi_of(cfg)->transfer(spi, 0xFF);
	cs(cfg, 0);
	return id;
}

static int flash_read(const struct device *dev, uint32_t addr, void *buf,
		      size_t len)
{
	const struct flash_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	if (!spi || addr + len > cfg->size)
		return -1;
	cs(cfg, 1);
	spi_of(cfg)->transfer(spi, CMD_READ_DATA);
	spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 16));
	spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 8));
	spi_of(cfg)->transfer(spi, (uint8_t)addr);
	uint8_t *p = buf;
	for (size_t i = 0; i < len; i++)
		p[i] = spi_of(cfg)->transfer(spi, 0xFF);
	cs(cfg, 0);
	return 0;
}

static int flash_write(const struct device *dev, uint32_t addr,
		       const void *buf, size_t len)
{
	const struct flash_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	const uint8_t *p = buf;
	if (!spi || addr + len > cfg->size)
		return -1;
	while (len) {
		uint32_t left = PAGE_SIZE - (addr % PAGE_SIZE);
		size_t chunk = len < left ? len : left;
		if (wait_ready(cfg) != 0)
			return -1;
		write_enable(cfg);
		cs(cfg, 1);
		spi_of(cfg)->transfer(spi, CMD_PAGE_PROGRAM);
		spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 16));
		spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 8));
		spi_of(cfg)->transfer(spi, (uint8_t)addr);
		for (size_t i = 0; i < chunk; i++)
			spi_of(cfg)->transfer(spi, p[i]);
		cs(cfg, 0);
		addr += chunk;
		p += chunk;
		len -= chunk;
	}
	return wait_ready(cfg);
}

static int flash_erase(const struct device *dev, uint32_t addr)
{
	const struct flash_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	if (!spi || addr >= cfg->size)
		return -1;
	if (wait_ready(cfg) != 0)
		return -1;
	write_enable(cfg);
	cs(cfg, 1);
	spi_of(cfg)->transfer(spi, CMD_SECTOR_ERASE);
	spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 16));
	spi_of(cfg)->transfer(spi, (uint8_t)(addr >> 8));
	spi_of(cfg)->transfer(spi, (uint8_t)addr);
	cs(cfg, 0);
	return wait_ready(cfg);
}

const struct flash_api flash_api = {
	.init = flash_device_init,
	.jedec_id = flash_jedec,
	.read = flash_read,
	.write = flash_write,
	.erase_sector = flash_erase,
};

static int block_read(const struct device *dev, uint32_t block, void *buf,
		      uint32_t count)
{
	const struct flash_config *cfg = dev->config;
	return flash_read(dev, block * cfg->sector_size, buf,
			  count * cfg->sector_size);
}

static int block_write(const struct device *dev, uint32_t block,
		       const void *buf, uint32_t count)
{
	const struct flash_config *cfg = dev->config;
	return flash_write(dev, block * cfg->sector_size, buf,
			   count * cfg->sector_size);
}

static int block_erase(const struct device *dev, uint32_t block,
		       uint32_t count)
{
	const struct flash_config *cfg = dev->config;
	for (uint32_t i = 0; i < count; i++) {
		if (flash_erase(dev, (block + i) * cfg->sector_size) != 0)
			return -1;
	}
	return 0;
}

struct block_api flash_block_api = {
	.block_size = 4096,
	.block_count = 0,
	.read = block_read,
	.write = block_write,
	.erase = block_erase,
};
