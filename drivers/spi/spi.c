/*
 * Portable SPI master driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "spi.h"
#include "soc.h"

int spi_device_init(const struct device *dev)
{
	const struct spi_config *cfg = dev->config;
	soc_gpio_clock_enable(cfg->sck_port);
	soc_gpio_clock_enable(cfg->miso_port);
	soc_gpio_clock_enable(cfg->mosi_port);
	soc_gpio_config(cfg->sck_port, cfg->sck_pin, SOC_GPIO_AF_PP,
			SOC_GPIO_NOPULL, cfg->sck_af);
	soc_gpio_config(cfg->miso_port, cfg->miso_pin, SOC_GPIO_AF_INPUT,
			SOC_GPIO_NOPULL, cfg->miso_af);
	soc_gpio_config(cfg->mosi_port, cfg->mosi_pin, SOC_GPIO_AF_PP,
			SOC_GPIO_NOPULL, cfg->mosi_af);
	return soc_spi_init(cfg->base, cfg->prescaler);
}

static int spi_init_api(const struct device *dev, uint32_t prescaler)
{
	const struct spi_config *cfg = dev->config;
	return soc_spi_init(cfg->base, prescaler ? prescaler : cfg->prescaler);
}

static uint8_t spi_transfer_api(const struct device *dev, uint8_t tx)
{
	const struct spi_config *cfg = dev->config;
	return soc_spi_transfer(cfg->base, tx);
}

const struct spi_api spi_api = {
	.init = spi_init_api,
	.transfer = spi_transfer_api,
};
