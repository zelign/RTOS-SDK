/*
 * Portable SDIO block driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "sdio.h"
#include "soc.h"

static void config_pin(const struct sdio_config *cfg, const void *port,
		       uint8_t pin)
{
	soc_gpio_clock_enable(port);
	soc_gpio_config(port, pin, SOC_GPIO_AF_PP, SOC_GPIO_NOPULL, cfg->af);
}

int sdio_device_init(const struct device *dev)
{
	const struct sdio_config *cfg = dev->config;
	config_pin(cfg, cfg->d0_port, cfg->d0_pin);
	config_pin(cfg, cfg->d1_port, cfg->d1_pin);
	config_pin(cfg, cfg->d2_port, cfg->d2_pin);
	config_pin(cfg, cfg->d3_port, cfg->d3_pin);
	config_pin(cfg, cfg->ck_port, cfg->ck_pin);
	config_pin(cfg, cfg->cmd_port, cfg->cmd_pin);
	return soc_sdio_init(cfg->base);
}

static int block_read(const struct device *dev, uint32_t block, void *buf,
		      uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	return soc_sdio_read_blocks(cfg->base, block, buf, count);
}

static int block_write(const struct device *dev, uint32_t block,
		       const void *buf, uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	return soc_sdio_write_blocks(cfg->base, block, buf, count);
}

static int block_erase(const struct device *dev, uint32_t block,
		       uint32_t count)
{
	(void)dev; (void)block; (void)count;
	return 0;
}

struct block_api sdio_block_api = {
	.block_size = 512,
	.block_count = 0,
	.read = block_read,
	.write = block_write,
	.erase = block_erase,
};
