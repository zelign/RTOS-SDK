/*
 * Portable SPI master driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "spi.h"
#include "soc.h"

#include "gpio.h"
static int spi_stm32_configure(const void *base, uint32_t prescaler);
static uint8_t spi_stm32_transceive(const void *base, uint8_t tx);

int spi_device_init(const struct device *dev)
{
	const struct spi_config *cfg = dev->config;
	gpio_stm32_clock_enable(cfg->sck_port);
	gpio_stm32_clock_enable(cfg->miso_port);
	gpio_stm32_clock_enable(cfg->mosi_port);
	gpio_stm32_pin_configure(cfg->sck_port, cfg->sck_pin, GPIO_STM32_AF_PP,
			GPIO_STM32_NOPULL, cfg->sck_af);
	gpio_stm32_pin_configure(cfg->miso_port, cfg->miso_pin, GPIO_STM32_AF_INPUT,
			GPIO_STM32_NOPULL, cfg->miso_af);
	gpio_stm32_pin_configure(cfg->mosi_port, cfg->mosi_pin, GPIO_STM32_AF_PP,
			GPIO_STM32_NOPULL, cfg->mosi_af);
	return spi_stm32_configure(cfg->base, cfg->prescaler);
}

static int spi_init_api(const struct device *dev, uint32_t prescaler)
{
	const struct spi_config *cfg = dev->config;
	return spi_stm32_configure(cfg->base, prescaler ? prescaler : cfg->prescaler);
}

static uint8_t spi_transfer_api(const struct device *dev, uint8_t tx)
{
	const struct spi_config *cfg = dev->config;
	return spi_stm32_transceive(cfg->base, tx);
}

const struct spi_api spi_api = {
	.init = spi_init_api,
	.transfer = spi_transfer_api,
};


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 SPI backend.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


static void spi_clock_enable(SPI_TypeDef *spi)
{
#if defined(STM32F103xE)
	if (spi == SPI1)
		RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
	else if (spi == SPI2)
		RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
	else if (spi == SPI3)
		RCC->APB1ENR |= RCC_APB1ENR_SPI3EN;
#else
	if (spi == SPI1)
		RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
	else if (spi == SPI2)
		RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
	else if (spi == SPI3)
		RCC->APB1ENR |= RCC_APB1ENR_SPI3EN;
#endif
}

static int spi_stm32_configure(const void *base, uint32_t prescaler)
{
	SPI_TypeDef *spi = (SPI_TypeDef *)base;
	if (!spi)
		return -1;
	spi_clock_enable(spi);
	spi->CR1 = 0;
	spi->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
		   ((prescaler & 0x7U) << 3) | SPI_CR1_SPE;
	return 0;
}

static uint8_t spi_stm32_transceive(const void *base, uint8_t tx)
{
	SPI_TypeDef *spi = (SPI_TypeDef *)base;
	while (!(spi->SR & SPI_SR_TXE))
		;
	*(volatile uint8_t *)&spi->DR = tx;
	while (!(spi->SR & SPI_SR_RXNE))
		;
	return *(volatile uint8_t *)&spi->DR;
}
