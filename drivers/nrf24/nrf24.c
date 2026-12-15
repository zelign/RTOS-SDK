/*
 * Portable nRF24L01+ driver over a generic SPI bus.
 * SPDX-License-Identifier: MIT
 */
#include "nrf24.h"
#include "soc.h"

#include "gpio.h"
#include "clock.h"
#include <stdio.h>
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
#define STATUS_MAX_RT 0x10
#define CONFIG_PWR_UP 0x02
#define CONFIG_EN_CRC 0x08
#define CONFIG_CRCO 0x04

static const struct device *spi_device_of(const struct nrf24_config *cfg)
{
	const struct device *spi;

	if (!cfg || !cfg->spi_name)
		return NULL;
	spi = device_get_binding(cfg->spi_name);
	if (!device_is_ready(spi) || !spi->api ||
	    !((const struct spi_api *)spi->api)->transfer)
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

static void csn(const struct nrf24_config *cfg, int v)
{
	gpio_stm32_pin_set(cfg->cs_port, cfg->cs_pin, v ? 0 : 1);
        (void)gpio_stm32_pin_get(cfg->cs_port, cfg->cs_pin);
        __DSB();
}
static void ce(const struct nrf24_config *cfg, int v)
{
	gpio_stm32_pin_set(cfg->ce_port, cfg->ce_pin, v);
}

static int write_reg(const struct device *dev, uint8_t reg,
		     const uint8_t *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = spi_device_of(cfg);
	uint8_t discard;
	int ret = 0;
	if (!spi || (len && !data))
		return -1;
	csn(cfg, 1);
	ret = spi_transfer(spi, (uint8_t)(CMD_W_REG | reg), &discard);
	for (size_t i = 0; ret == 0 && i < len; i++)
		ret = spi_transfer(spi, data[i], &discard);
	csn(cfg, 0);
	return ret;
}

static int read_reg(const struct device *dev, uint8_t reg, uint8_t *data,
		    size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = spi_device_of(cfg);
	uint8_t discard;
	int ret = 0;
	if (!spi || (len && !data))
		return -1;
	csn(cfg, 1);
	ret = spi_transfer(spi, (uint8_t)(CMD_R_REG | reg), &discard);
	for (size_t i = 0; ret == 0 && i < len; i++)
		ret = spi_transfer(spi, CMD_NOP, &data[i]);
	csn(cfg, 0);
	return ret;
}

int nrf24_device_init(const struct device *dev)
{
	const struct nrf24_config *cfg = dev->config;
	if (!cfg || !spi_device_of(cfg) || !cfg->cs_port || !cfg->ce_port ||
	    !cfg->irq_port || gpio_stm32_clock_enable(cfg->cs_port) != 0 ||
	    gpio_stm32_clock_enable(cfg->ce_port) != 0 ||
	    gpio_stm32_clock_enable(cfg->irq_port) != 0)
		return -1;
	if (gpio_stm32_pin_configure(cfg->cs_port, cfg->cs_pin,
			GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0) != 0 ||
	    gpio_stm32_pin_configure(cfg->ce_port, cfg->ce_pin,
			GPIO_STM32_OUTPUT_PP, GPIO_STM32_NOPULL, 0) != 0 ||
	    gpio_stm32_pin_configure(cfg->irq_port, cfg->irq_pin,
			GPIO_STM32_INPUT, GPIO_STM32_PULLUP, 0) != 0)
		return -1;
	csn(cfg, 0); ce(cfg, 0);
	uint8_t initial_status = 0xFFU;
	if (read_reg(dev, REG_STATUS, &initial_status, 1) != 0)
		return -2;
	printf("[nrf24] initial STATUS=0x%02x\n", initial_status);
	if (initial_status == 0xFFU)
		return -3;
	uint8_t v = CONFIG_EN_CRC | CONFIG_CRCO | CONFIG_PWR_UP;
	uint8_t one = 1, ch = 76, rate = 0x06, width = 32;
	uint8_t addr[5] = { 0xE7, 0xE7, 0xE7, 0xE7, 0xE7 };
	if (write_reg(dev, REG_CONFIG, &v, 1) != 0 ||
	    write_reg(dev, REG_EN_AA, &one, 1) != 0 ||
	    write_reg(dev, REG_EN_RXADDR, &one, 1) != 0 ||
	    write_reg(dev, REG_RF_CH, &ch, 1) != 0 ||
	    write_reg(dev, REG_RF_SETUP, &rate, 1) != 0 ||
	    write_reg(dev, REG_RX_ADDR_P0, addr, sizeof(addr)) != 0 ||
	    write_reg(dev, REG_TX_ADDR, addr, sizeof(addr)) != 0 ||
	    write_reg(dev, REG_RX_PW_P0, &width, 1) != 0)
		return -1;
	clock_delay_us(2000);
	        uint8_t config_read = 0, channel_read = 0;
        if (read_reg(dev, REG_CONFIG, &config_read, 1) != 0 ||
            read_reg(dev, REG_RF_CH, &channel_read, 1) != 0)
                return -2;
        if (config_read != v || channel_read != ch) {
                printf("[nrf24] verify config=0x%02x channel=%u expected=0x%02x/%u\n",
                       config_read, channel_read, v, ch);
                return -3;
        }
        return 0;
}

static int nrf_send(const struct device *dev, const void *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = spi_device_of(cfg);
	const uint8_t *p = (const uint8_t *)data;
	uint8_t discard;
	if (!spi || !data || len == 0U || len > 32U)
		return -1;
	ce(cfg, 0); csn(cfg, 1);
	int ret = spi_transfer(spi, CMD_W_TX, &discard);
	for (size_t i = 0; ret == 0 && i < len; i++)
		ret = spi_transfer(spi, p[i], &discard);
	csn(cfg, 0); ce(cfg, 1);
	if (ret != 0) {
		ce(cfg, 0);
		return ret;
	}
	clock_delay_us(100);
	ce(cfg, 0);
	for (uint32_t elapsed = 0; elapsed < 20000U; elapsed += 100U) {
		uint8_t status = 0;
		if (read_reg(dev, REG_STATUS, &status, 1) != 0)
			return -1;
		if (status & STATUS_TX_DS) {
			uint8_t clear = STATUS_TX_DS;
			return write_reg(dev, REG_STATUS, &clear, 1);
		}
		if (status & STATUS_MAX_RT) {
			uint8_t clear = STATUS_MAX_RT;
			(void)write_reg(dev, REG_STATUS, &clear, 1);
			return -1;
		}
		clock_delay_us(100);
	}
	return -1;
}

static int nrf_recv(const struct device *dev, void *data, size_t len)
{
	const struct nrf24_config *cfg = dev->config;
	const struct device *spi = spi_device_of(cfg);
	uint8_t discard;
	if (!spi || !data || len == 0U || len > 32U)
		return -1;
	uint8_t status = 0;
	if (read_reg(dev, REG_STATUS, &status, 1) != 0)
		return -1;
	if (!(status & STATUS_RX_DR))
		return -1;
	csn(cfg, 1);
	int ret = spi_transfer(spi, CMD_R_RX, &discard);
	uint8_t *p = data;
	for (size_t i = 0; ret == 0 && i < len; i++)
		ret = spi_transfer(spi, CMD_NOP, &p[i]);
	csn(cfg, 0);
	if (ret != 0)
		return ret;
	uint8_t clear = STATUS_RX_DR;
	return write_reg(dev, REG_STATUS, &clear, 1);
}

const struct nrf24_api nrf24_api = {
	.init = nrf24_device_init,
	.write_reg = write_reg,
	.read_reg = read_reg,
	.send = nrf_send,
	.recv = nrf_recv,
};
