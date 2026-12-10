/*
 * Portable nRF24L01+ driver over a generic SPI bus.
 * SPDX-License-Identifier: MIT
 */
#include "nrf24.h"
#include "soc.h"

#define REG_CONFIG 0x00
#define REG_EN_AA 0x01
#define REG_EN_RXADDR 0x02
#define REG_RF_CH 0x05
#define REG_RF_SETUP 0x06
#define REG_STATUS 0x07
#define REG_RX_ADDR_P0 0x0A
#define REG_TX_ADDR 0x10
#define REG_RX_PW_P0 0x11
#define CMD_R_REG 0x00
#define CMD_W_REG 0x20
#define CMD_R_RX 0x61
#define CMD_W_TX 0xA0
#define CMD_FLUSH_TX 0xE1
#define CMD_FLUSH_RX 0xE2
#define CMD_NOP 0xFF
#define STATUS_RX_DR 0x40
#define STATUS_TX_DS 0x20
#define CONFIG_PWR_UP 0x02
#define CONFIG_EN_CRC 0x08
#define CONFIG_CRCO 0x04

static const struct spi_api *spi_api_of(const struct nrf24_config *cfg)
{
	const struct device *spi = device_get_binding(cfg->spi_name);
	return spi ? (const struct spi_api *)spi->api : NULL;
}

static void csn(const struct nrf24_config *cfg, int v)
{
	soc_gpio_set(cfg->cs_port, cfg->cs_pin, v ? 0 : 1);
}
static void ce(const struct nrf24_config *cfg, int v)
{
	soc_gpio_set(cfg->ce_port, cfg->ce_pin, v);
}

static int write_reg(const struct device *dev, uint8_t reg,
		     const uint8_t *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	const struct spi_api *api = spi_api_of(cfg);
	if (!spi || !api)
		return -1;
	csn(cfg, 1);
	api->transfer(spi, (uint8_t)(CMD_W_REG | reg));
	for (size_t i = 0; i < len; i++)
		api->transfer(spi, data[i]);
	csn(cfg, 0);
	return 0;
}

static int read_reg(const struct device *dev, uint8_t reg, uint8_t *data,
		    size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	const struct spi_api *api = spi_api_of(cfg);
	if (!spi || !api)
		return -1;
	csn(cfg, 1);
	api->transfer(spi, (uint8_t)(CMD_R_REG | reg));
	for (size_t i = 0; i < len; i++)
		data[i] = api->transfer(spi, CMD_NOP);
	csn(cfg, 0);
	return 0;
}

int nrf24_device_init(const struct device *dev)
{
	const struct nrf24_config *cfg = dev->config;
	soc_gpio_clock_enable(cfg->cs_port);
	soc_gpio_clock_enable(cfg->ce_port);
	soc_gpio_clock_enable(cfg->irq_port);
	soc_gpio_config(cfg->cs_port, cfg->cs_pin, SOC_GPIO_OUTPUT_PP,
			SOC_GPIO_NOPULL, 0);
	soc_gpio_config(cfg->ce_port, cfg->ce_pin, SOC_GPIO_OUTPUT_PP,
			SOC_GPIO_NOPULL, 0);
	soc_gpio_config(cfg->irq_port, cfg->irq_pin, SOC_GPIO_INPUT,
			SOC_GPIO_PULLUP, 0);
	csn(cfg, 0); ce(cfg, 0);
	uint8_t v = CONFIG_EN_CRC | CONFIG_CRCO | CONFIG_PWR_UP;
	uint8_t one = 1, ch = 76, rate = 0x06, width = 32;
	uint8_t addr[5] = { 0xE7, 0xE7, 0xE7, 0xE7, 0xE7 };
	write_reg(dev, REG_CONFIG, &v, 1);
	write_reg(dev, REG_EN_AA, &one, 1);
	write_reg(dev, REG_EN_RXADDR, &one, 1);
	write_reg(dev, REG_RF_CH, &ch, 1);
	write_reg(dev, REG_RF_SETUP, &rate, 1);
	write_reg(dev, REG_RX_ADDR_P0, addr, sizeof(addr));
	write_reg(dev, REG_TX_ADDR, addr, sizeof(addr));
	write_reg(dev, REG_RX_PW_P0, &width, 1);
	return 0;
}

static int nrf_send(const struct device *dev, const void *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	const struct spi_api *api = spi_api_of(cfg);
	if (!spi || !api)
		return -1;
	if (len > 32) len = 32;
	ce(cfg, 0); csn(cfg, 1);
	api->transfer(spi, CMD_W_TX);
	const uint8_t *p = data;
	for (size_t i = 0; i < len; i++)
		api->transfer(spi, p[i]);
	csn(cfg, 0); ce(cfg, 1);
	soc_delay_us(100);
	ce(cfg, 0);
	uint8_t status = 0;
	read_reg(dev, REG_STATUS, &status, 1);
	return (status & STATUS_TX_DS) ? 0 : -1;
}

static int nrf_recv(const struct device *dev, void *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = device_get_binding(cfg->spi_name);
	const struct spi_api *api = spi_api_of(cfg);
	if (!spi || !api)
		return -1;
	if (len > 32) len = 32;
	uint8_t status = 0;
	read_reg(dev, REG_STATUS, &status, 1);
	if (!(status & STATUS_RX_DR))
		return -1;
	csn(cfg, 1);
	api->transfer(spi, CMD_R_RX);
	uint8_t *p = data;
	for (size_t i = 0; i < len; i++)
		p[i] = api->transfer(spi, CMD_NOP);
	csn(cfg, 0);
	uint8_t clear = STATUS_RX_DR;
	write_reg(dev, REG_STATUS, &clear, 1);
	return 0;
}

const struct nrf24_api nrf24_api = {
	.init = nrf24_device_init,
	.write_reg = write_reg,
	.read_reg = read_reg,
	.send = nrf_send,
	.recv = nrf_recv,
};
