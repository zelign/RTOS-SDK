/*
 * STM32F1 SPI2 master (PB13 SCK, PB14 MISO, PB15 MOSI).
 * Shared by W25Q64 and nRF24L01.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include <stm32f1xx.h>

static int spi2_init(uint32_t prescaler)
{
	RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
	gpio_f1_clock_enable(BOARD_SPI2_SCK_PORT);
	gpio_f1_clock_enable(BOARD_SPI2_MISO_PORT);
	gpio_f1_clock_enable(BOARD_SPI2_MOSI_PORT);

	BOARD_SPI2_SCK_PORT->CRH =
		(BOARD_SPI2_SCK_PORT->CRH &
		 ~(0xFU << ((BOARD_SPI2_SCK_PIN & 7U) * 4U))) |
		(0xBU << ((BOARD_SPI2_SCK_PIN & 7U) * 4U));
	BOARD_SPI2_MOSI_PORT->CRH =
		(BOARD_SPI2_MOSI_PORT->CRH &
		 ~(0xFU << ((BOARD_SPI2_MOSI_PIN & 7U) * 4U))) |
		(0xBU << ((BOARD_SPI2_MOSI_PIN & 7U) * 4U));
	BOARD_SPI2_MISO_PORT->CRH =
		(BOARD_SPI2_MISO_PORT->CRH &
		 ~(0xFU << ((BOARD_SPI2_MISO_PIN & 7U) * 4U))) |
		(0x4U << ((BOARD_SPI2_MISO_PIN & 7U) * 4U));

	SPI2->CR1 = 0;
	SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
		    ((prescaler & 0x7U) << 3);
	SPI2->CR1 |= SPI_CR1_SPE;
	return 0;
}

static uint8_t spi2_transfer(uint8_t tx)
{
	while (!(SPI2->SR & SPI_SR_TXE))
		;
	*(volatile uint8_t *)&SPI2->DR = tx;
	while (!(SPI2->SR & SPI_SR_RXNE))
		;
	return *(volatile uint8_t *)&SPI2->DR;
}

static const struct spi_api spi2_api = {
	.init = spi2_init,
	.transfer = spi2_transfer,
};

static int spi2_dev_init(const struct device *dev)
{
	(void)dev;
	return spi2_init(2);
}

DEVICE_DEFINE(spi2, "z100mini-spi2", spi2_dev_init, NULL, NULL, &spi2_api,
	      DEVICE_INIT_PRE_KERNEL);

/* Convenience wrappers used by W25Q64 / nRF24L01 drivers. */
int spi2_bus_init(void)
{
	return spi2_init(2);
}

uint8_t spi2_bus_transfer(uint8_t tx)
{
	return spi2_transfer(tx);
}
