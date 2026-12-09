/*
 * nRF24L01+ 2.4 GHz transceiver on SPI2.
 * CSN PG7, CE PG8, IRQ PG6 (from the Z100 Mini schematic).
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include "spi_f1.h"
#include <string.h>

#define NRF_REG_CONFIG 0x00
#define NRF_REG_EN_AA 0x01
#define NRF_REG_EN_RXADDR 0x02
#define NRF_REG_SETUP_AW 0x03
#define NRF_REG_RF_CH 0x05
#define NRF_REG_RF_SETUP 0x06
#define NRF_REG_STATUS 0x07
#define NRF_REG_RX_ADDR_P0 0x0A
#define NRF_REG_TX_ADDR 0x10
#define NRF_REG_RX_PW_P0 0x11
#define NRF_CMD_R_REGISTER 0x00
#define NRF_CMD_W_REGISTER 0x20
#define NRF_CMD_R_RX_PAYLOAD 0x61
#define NRF_CMD_W_TX_PAYLOAD 0xA0
#define NRF_CMD_FLUSH_TX 0xE1
#define NRF_CMD_FLUSH_RX 0xE2
#define NRF_CMD_NOP 0xFF
#define NRF_STATUS_RX_DR 0x40
#define NRF_STATUS_TX_DS 0x20
#define NRF_CONFIG_PWR_UP 0x02
#define NRF_CONFIG_PRIM_RX 0x01
#define NRF_CONFIG_EN_CRC 0x08
#define NRF_CONFIG_CRCO 0x04

static void csn(int level)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio->set(BOARD_NRF_CS_PORT, BOARD_NRF_CS_PIN, level ? 0 : 1);
}

static void ce(int level)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio->set(BOARD_NRF_CE_PORT, BOARD_NRF_CE_PIN, level);
}

static int nrf_write_reg(uint8_t reg, const uint8_t *data, size_t len)
{
	csn(1);
	spi2_bus_transfer((uint8_t)(NRF_CMD_W_REGISTER | reg));
	for (size_t i = 0; i < len; i++)
		spi2_bus_transfer(data[i]);
	csn(0);
	return 0;
}

static int nrf_read_reg(uint8_t reg, uint8_t *data, size_t len)
{
	csn(1);
	spi2_bus_transfer((uint8_t)(NRF_CMD_R_REGISTER | reg));
	for (size_t i = 0; i < len; i++)
		data[i] = spi2_bus_transfer(NRF_CMD_NOP);
	csn(0);
	return 0;
}

static int nrf_init(void)
{
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio_f1_clock_enable(BOARD_NRF_CS_PORT);
	gpio_f1_clock_enable(BOARD_NRF_CE_PORT);
	gpio_f1_clock_enable(BOARD_NRF_IRQ_PORT);
	gpio->configure(BOARD_NRF_CS_PORT, BOARD_NRF_CS_PIN, GPIO_F1_OUT_50MHZ,
			GPIO_F1_CNF_PP);
	gpio->configure(BOARD_NRF_CE_PORT, BOARD_NRF_CE_PIN, GPIO_F1_OUT_50MHZ,
			GPIO_F1_CNF_PP);
	gpio->configure(BOARD_NRF_IRQ_PORT, BOARD_NRF_IRQ_PIN, GPIO_F1_INPUT,
			GPIO_F1_CNF_PULL);
	gpio->set(BOARD_NRF_CS_PORT, BOARD_NRF_CS_PIN, 1);
	ce(0);
	spi2_bus_init();

	uint8_t cfg = NRF_CONFIG_EN_CRC | NRF_CONFIG_CRCO | NRF_CONFIG_PWR_UP;
	uint8_t one = 1;
	uint8_t addr[5] = { 0xE7, 0xE7, 0xE7, 0xE7, 0xE7 };
	uint8_t ch = 76;
	uint8_t rate = 0x06; /* 1 Mbps, 0 dBm */
	uint8_t width = 32;

	nrf_write_reg(NRF_REG_CONFIG, &cfg, 1);
	nrf_write_reg(NRF_REG_EN_AA, &one, 1);
	nrf_write_reg(NRF_REG_EN_RXADDR, &one, 1);
	nrf_write_reg(NRF_REG_RF_CH, &ch, 1);
	nrf_write_reg(NRF_REG_RF_SETUP, &rate, 1);
	nrf_write_reg(NRF_REG_RX_ADDR_P0, addr, sizeof(addr));
	nrf_write_reg(NRF_REG_TX_ADDR, addr, sizeof(addr));
	nrf_write_reg(NRF_REG_RX_PW_P0, &width, 1);
	csn(1);
	spi2_bus_transfer(NRF_CMD_FLUSH_TX);
	spi2_bus_transfer(NRF_CMD_FLUSH_RX);
	csn(0);
	return 0;
}

static int nrf_send(const void *data, size_t len)
{
	if (len > 32)
		len = 32;
	ce(0);
	csn(1);
	spi2_bus_transfer(NRF_CMD_W_TX_PAYLOAD);
	const uint8_t *p = data;
	for (size_t i = 0; i < len; i++)
		spi2_bus_transfer(p[i]);
	csn(0);
	ce(1);
	for (volatile int i = 0; i < 20000; i++)
		;
	ce(0);
	uint8_t status = 0;
	nrf_read_reg(NRF_REG_STATUS, &status, 1);
	return (status & NRF_STATUS_TX_DS) ? 0 : -1;
}

static int nrf_recv(void *data, size_t len)
{
	if (len > 32)
		len = 32;
	uint8_t status = 0;
	nrf_read_reg(NRF_REG_STATUS, &status, 1);
	if (!(status & NRF_STATUS_RX_DR))
		return -1;
	csn(1);
	spi2_bus_transfer(NRF_CMD_R_RX_PAYLOAD);
	uint8_t *p = data;
	for (size_t i = 0; i < len; i++)
		p[i] = spi2_bus_transfer(NRF_CMD_NOP);
	csn(0);
	uint8_t clear = NRF_STATUS_RX_DR;
	nrf_write_reg(NRF_REG_STATUS, &clear, 1);
	return 0;
}

static const struct nrf24_api nrf_api = {
	.init = nrf_init,
	.write_reg = nrf_write_reg,
	.read_reg = nrf_read_reg,
	.send = nrf_send,
	.recv = nrf_recv,
};

static int nrf_dev_init(const struct device *dev)
{
	(void)dev;
	return nrf_init();
}

DEVICE_DEFINE(nrf24, "z100mini-nrf24", nrf_dev_init, NULL, NULL, &nrf_api,
	      DEVICE_INIT_POST_KERNEL);
