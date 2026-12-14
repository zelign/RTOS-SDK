/*
 * Portable SPI master driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "spi.h"
#include "soc.h"

#include "gpio.h"
static int spi_stm32_configure(const void *base, uint32_t prescaler, unsigned int flags);
static int spi_stm32_transceive(const void *base, uint8_t tx, uint8_t *rx);

int spi_device_init(const struct device *dev)
{
	const struct spi_config *cfg = dev->config;
	if (!cfg || !cfg->sck_port || !cfg->miso_port || !cfg->mosi_port)
		return -1;
	if (gpio_stm32_clock_enable(cfg->sck_port) != 0 ||
	    gpio_stm32_clock_enable(cfg->miso_port) != 0 ||
	    gpio_stm32_clock_enable(cfg->mosi_port) != 0)
		return -1;
	if (gpio_stm32_pin_configure(cfg->sck_port, cfg->sck_pin,
			GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, cfg->sck_af) != 0 ||
	    gpio_stm32_pin_configure(cfg->miso_port, cfg->miso_pin,
			GPIO_STM32_AF_INPUT, GPIO_STM32_NOPULL,
			cfg->miso_af) != 0 ||
	    gpio_stm32_pin_configure(cfg->mosi_port, cfg->mosi_pin,
			GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, cfg->mosi_af) != 0)
		return -1;
	return spi_stm32_configure(cfg->base, cfg->prescaler, 0);
}

static int spi_init_api(const struct device *dev, uint32_t prescaler)
{
	const struct spi_config *cfg = dev->config;
	if (!cfg)
		return -1;
	return spi_stm32_configure(cfg->base,
			prescaler ? prescaler : cfg->prescaler, 0);
}

static int spi_transfer_api(const struct device *dev, uint8_t tx, uint8_t *rx)
{
	const struct spi_config *cfg = dev->config;
	if (!cfg)
		return -1;
	return spi_stm32_transceive(cfg->base, tx, rx);
}

static int spi_configure_api(const struct device *dev, uint32_t prescaler, unsigned int flags)
{
	const struct spi_config *cfg = dev->config;
	if (!cfg || (flags & ~(SPI_FLAG_CPOL | SPI_FLAG_CPHA | SPI_FLAG_LSB)))
		return -1;
	return spi_stm32_configure(cfg->base, prescaler, flags);
}

const struct spi_api spi_api = {
	.configure = spi_configure_api,
	.init = spi_init_api,
	.transfer = spi_transfer_api,
};


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 SPI backend.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


static int spi_clock_enable(SPI_TypeDef *spi)
{
        if (spi == SPI1) {
                RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
                (void)RCC->APB2ENR;
        } else if (spi == SPI2) {
                RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
                (void)RCC->APB1ENR;
        } else if (spi == SPI3) {
                RCC->APB1ENR |= RCC_APB1ENR_SPI3EN;
                (void)RCC->APB1ENR;
        } else {
                return -1;
        }
        __DSB();
        return 0;
}

static int spi_stm32_configure(const void *base, uint32_t prescaler, unsigned int flags)
{
	SPI_TypeDef *spi = (SPI_TypeDef *)base;
	if (!spi || prescaler > 7U || spi_clock_enable(spi) != 0)
		return -1;
	spi->CR1 = 0;
	spi->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
		   ((prescaler & 0x7U) << 3) |
		   ((flags & SPI_FLAG_CPOL) ? SPI_CR1_CPOL : 0U) |
		   ((flags & SPI_FLAG_CPHA) ? SPI_CR1_CPHA : 0U) |
		   ((flags & SPI_FLAG_LSB) ? SPI_CR1_LSBFIRST : 0U) | SPI_CR1_SPE;
	return 0;
}

static int spi_stm32_transceive(const void *base, uint8_t tx, uint8_t *rx)
{
        SPI_TypeDef *spi = (SPI_TypeDef *)base;
        uint32_t timeout = 100000U;
        if (!spi || !rx)
                return -1;
        while (!(spi->SR & SPI_SR_TXE)) {
                if (--timeout == 0U)
                        return -1;
        }
        *(volatile uint8_t *)&spi->DR = tx;
        timeout = 100000U;
        while (!(spi->SR & SPI_SR_RXNE)) {
                if (--timeout == 0U)
                        return -1;
        }
        *rx = *(volatile uint8_t *)&spi->DR;
        timeout = 100000U;
        while (spi->SR & SPI_SR_BSY) {
                if (--timeout == 0U)
                        return -1;
        }
        return 0;
}
