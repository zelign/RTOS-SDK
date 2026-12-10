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

int soc_spi_init(const void *base, uint32_t prescaler)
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

uint8_t soc_spi_transfer(const void *base, uint8_t tx)
{
	SPI_TypeDef *spi = (SPI_TypeDef *)base;
	while (!(spi->SR & SPI_SR_TXE))
		;
	*(volatile uint8_t *)&spi->DR = tx;
	while (!(spi->SR & SPI_SR_RXNE))
		;
	return *(volatile uint8_t *)&spi->DR;
}
