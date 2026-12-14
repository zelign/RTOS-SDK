/*
 * Portable SPI NOR flash driver (W25Q16/W25Q64 and compatible).
 * SPDX-License-Identifier: MIT
 */
#include "nor_flash.h"
#include "soc.h"

#include "gpio.h"

#define CMD_WRITE_ENABLE 0x06U
#define CMD_READ_STATUS1 0x05U
#define CMD_READ_DATA 0x03U
#define CMD_PAGE_PROGRAM 0x02U
#define CMD_SECTOR_ERASE 0x20U
#define CMD_JEDEC_ID 0x9FU
#define STATUS_BUSY 0x01U
#define PAGE_SIZE 256U
#define ERASE_SIZE 4096U
#define FLASH_ADDRESS_LIMIT 0x01000000U
#define FLASH_READY_POLLS 1000000U

static const struct device *spi_device(const struct flash_config *cfg)
{
	const struct device *spi;

	if (!cfg || !cfg->spi_name)
		return NULL;
	spi = device_get_binding(cfg->spi_name);
	if (!device_is_ready(spi) || !spi->api)
		return NULL;
	if (!((const struct spi_api *)spi->api)->transfer)
		return NULL;
	return spi;
}

static int spi_transfer(const struct device *spi, uint8_t tx, uint8_t *rx)
{
	const struct spi_api *api;

	if (!spi || !rx || !spi->api)
		return -1;
	api = (const struct spi_api *)spi->api;
	return api->transfer ? api->transfer(spi, tx, rx) : -1;
}

static void cs(const struct flash_config *cfg, int select)
{
	gpio_stm32_pin_set(cfg->cs_port, cfg->cs_pin, select ? 0 : 1);
}

static int read_status(const struct flash_config *cfg,
		       const struct device *spi, uint8_t *status)
{
	uint8_t discard;
	int ret;

	cs(cfg, 1);
	ret = spi_transfer(spi, CMD_READ_STATUS1, &discard);
	if (ret == 0)
		ret = spi_transfer(spi, 0xFFU, status);
	cs(cfg, 0);
	return ret;
}

static int wait_ready(const struct flash_config *cfg,
		      const struct device *spi)
{
	for (uint32_t i = 0; i < FLASH_READY_POLLS; i++) {
		uint8_t status;

		if (read_status(cfg, spi, &status) != 0)
			return -1;
		if (!(status & STATUS_BUSY))
			return 0;
	}
	return -1;
}

static int write_enable(const struct flash_config *cfg,
			const struct device *spi)
{
	uint8_t discard;
	int ret;

	cs(cfg, 1);
	ret = spi_transfer(spi, CMD_WRITE_ENABLE, &discard);
	cs(cfg, 0);
	return ret;
}

static int exchange(const struct flash_config *cfg, const struct device *spi,
		    uint8_t *data, size_t len)
{
	if (!cfg || !spi || !data || !len)
		return -1;
	int ret = 0;
	cs(cfg, 1);
	for (size_t i = 0; i < len && !ret; i++)
		ret = spi_transfer(spi, data[i], &data[i]);
	cs(cfg, 0);
	return ret;
}

static int flash_exchange(const struct device *dev, uint8_t *data, size_t len)
{
	const struct flash_config *cfg = dev->config;
	return exchange(cfg, spi_device(cfg), data, len);
}

static int read_jedec(const struct flash_config *cfg,
		      const struct device *spi, uint32_t *id)
{
	uint8_t data[] = {CMD_JEDEC_ID, 0xff, 0xff, 0xff};
	if (!id)
		return -1;
	int ret = exchange(cfg, spi, data, sizeof(data));
	if (!ret)
		*id = ((uint32_t)data[1] << 16) | ((uint32_t)data[2] << 8) | data[3];
	return ret;
}

static int flash_id_supported(uint32_t id, uint32_t required_size)
{
        uint8_t manufacturer = (uint8_t)(id >> 16);
        uint8_t memory_type = (uint8_t)(id >> 8);
        uint8_t capacity = (uint8_t)id;
        uint64_t bytes;

        if (!id || id == 0xFFFFFFU || memory_type != 0x40U ||
            capacity < 20U || capacity > 31U)
                return 0;
        if (manufacturer != 0xEFU && manufacturer != 0x68U &&
            manufacturer != 0xC8U && manufacturer != 0x5EU &&
            manufacturer != 0x0BU && manufacturer != 0xA1U)
                return 0;
        bytes = 1ULL << capacity;
        return bytes >= required_size;
}

int flash_device_init(const struct device *dev)
{
	const struct flash_config *cfg;
	const struct device *spi;
	uint32_t id;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	if (!cfg->cs_port || cfg->size == 0U ||
	    cfg->size > FLASH_ADDRESS_LIMIT || cfg->sector_size != ERASE_SIZE ||
	    cfg->size % cfg->sector_size != 0U)
		return -1;
	spi = spi_device(cfg);
	if (!spi || gpio_stm32_clock_enable(cfg->cs_port) != 0 ||
	    gpio_stm32_pin_configure(cfg->cs_port, cfg->cs_pin,
			GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0) != 0)
		return -1;
	cs(cfg, 0);
	if (read_jedec(cfg, spi, &id) != 0)
		return -1;
	if (cfg->jedec_id && id != cfg->jedec_id &&
            !flash_id_supported(id, cfg->size))
                return -1;
        return 0;
}

static uint32_t flash_jedec(const struct device *dev)
{
	const struct flash_config *cfg;
	const struct device *spi;
	uint32_t id = 0;

	if (!dev || !dev->config)
		return 0;
	cfg = (const struct flash_config *)dev->config;
	spi = spi_device(cfg);
	if (spi)
		(void)read_jedec(cfg, spi, &id);
	return id;
}

static int flash_read(const struct device *dev, uint32_t addr, void *buf,
		      size_t len)
{
	const struct flash_config *cfg;
	const struct device *spi;
	uint8_t discard;
	uint8_t *p = (uint8_t *)buf;
	int ret;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	if (addr > cfg->size || len > cfg->size - addr || (len && !buf))
		return -1;
	if (len == 0U)
		return 0;
	spi = spi_device(cfg);
	if (!spi)
		return -1;
	cs(cfg, 1);
	ret = spi_transfer(spi, CMD_READ_DATA, &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)(addr >> 16), &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)(addr >> 8), &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)addr, &discard);
	for (size_t i = 0; ret == 0 && i < len; i++)
		ret = spi_transfer(spi, 0xFFU, &p[i]);
	cs(cfg, 0);
	return ret;
}

static int flash_write(const struct device *dev, uint32_t addr,
		       const void *buf, size_t len)
{
	const struct flash_config *cfg;
	const struct device *spi;
	const uint8_t *p = (const uint8_t *)buf;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	if (addr > cfg->size || len > cfg->size - addr || (len && !buf))
		return -1;
	if (len == 0U)
		return 0;
	spi = spi_device(cfg);
	if (!spi)
		return -1;
	while (len) {
		uint32_t left = PAGE_SIZE - (addr % PAGE_SIZE);
		size_t chunk = len < left ? len : left;
		uint8_t discard;
		int ret;

		if (wait_ready(cfg, spi) != 0 || write_enable(cfg, spi) != 0)
			return -1;
		cs(cfg, 1);
		ret = spi_transfer(spi, CMD_PAGE_PROGRAM, &discard);
		if (ret == 0)
			ret = spi_transfer(spi, (uint8_t)(addr >> 16), &discard);
		if (ret == 0)
			ret = spi_transfer(spi, (uint8_t)(addr >> 8), &discard);
		if (ret == 0)
			ret = spi_transfer(spi, (uint8_t)addr, &discard);
		for (size_t i = 0; ret == 0 && i < chunk; i++)
			ret = spi_transfer(spi, p[i], &discard);
		cs(cfg, 0);
		if (ret != 0)
			return ret;
		addr += (uint32_t)chunk;
		p += chunk;
		len -= chunk;
	}
	return wait_ready(cfg, spi);
}

static int flash_erase(const struct device *dev, uint32_t addr)
{
	const struct flash_config *cfg;
	const struct device *spi;
	uint8_t discard;
	int ret;

	if (!dev || !dev->config)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	if (addr >= cfg->size || addr % cfg->sector_size != 0U)
		return -1;
	spi = spi_device(cfg);
	if (!spi || wait_ready(cfg, spi) != 0 || write_enable(cfg, spi) != 0)
		return -1;
	cs(cfg, 1);
	ret = spi_transfer(spi, CMD_SECTOR_ERASE, &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)(addr >> 16), &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)(addr >> 8), &discard);
	if (ret == 0)
		ret = spi_transfer(spi, (uint8_t)addr, &discard);
	cs(cfg, 0);
	return ret == 0 ? wait_ready(cfg, spi) : ret;
}

static int block_geometry(const struct device *dev, uint32_t *block_size,
			  uint32_t *block_count)
{
	const struct flash_config *cfg;

	if (!dev || !dev->config || !block_size || !block_count)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	if (cfg->sector_size != ERASE_SIZE || !cfg->size ||
	    cfg->size % cfg->sector_size)
		return -1;
	*block_size = cfg->sector_size;
	*block_count = cfg->size / cfg->sector_size;
	return 0;
}

static int block_range(const struct device *dev, uint32_t block,
		       uint32_t count, uint32_t *addr, uint32_t *bytes)
{
	uint32_t block_size, block_count;

	if (block_geometry(dev, &block_size, &block_count) != 0 ||
	    block > block_count || count > block_count - block)
		return -1;
	*addr = block * block_size;
	*bytes = count * block_size;
	return 0;
}

static int block_read(const struct device *dev, uint32_t block, void *buf,
		      uint32_t count)
{
	uint32_t addr, bytes;

	if (block_range(dev, block, count, &addr, &bytes) != 0)
		return -1;
	return flash_read(dev, addr, buf, bytes);
}

static int block_write(const struct device *dev, uint32_t block,
		       const void *buf, uint32_t count)
{
	const struct flash_config *cfg;
	const uint8_t *p = (const uint8_t *)buf;
	uint32_t addr, bytes;

	if (block_range(dev, block, count, &addr, &bytes) != 0 ||
	    (bytes && !buf))
		return -1;
	cfg = (const struct flash_config *)dev->config;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t sector_addr = addr + i * cfg->sector_size;
		if (flash_erase(dev, sector_addr) != 0 ||
		    flash_write(dev, sector_addr,
				p + (size_t)i * cfg->sector_size,
				cfg->sector_size) != 0)
			return -1;
	}
	return 0;
}

static int block_erase(const struct device *dev, uint32_t block,
		       uint32_t count)
{
	const struct flash_config *cfg;
	uint32_t addr, bytes;

	if (block_range(dev, block, count, &addr, &bytes) != 0)
		return -1;
	cfg = (const struct flash_config *)dev->config;
	(void)bytes;
	for (uint32_t i = 0; i < count; i++) {
		if (flash_erase(dev, addr + i * cfg->sector_size) != 0)
			return -1;
	}
	return 0;
}

const struct flash_api flash_api = {
	.init = flash_device_init,
	.exchange = flash_exchange,
	.jedec_id = flash_jedec,
	.read = flash_read,
	.write = flash_write,
	.erase_sector = flash_erase,
};

const struct block_api flash_block_api = {
	.get_geometry = block_geometry,
	.read = block_read,
	.write = block_write,
	.erase = block_erase,
};
