/*
 * Portable SDIO block driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "sdio.h"
#include "soc.h"

#include "gpio.h"
static int sdio_stm32_init(const void *base);
static int sdio_stm32_read(const void *base, uint32_t block, void *buf, uint32_t count);
static int sdio_stm32_write(const void *base, uint32_t block, const void *buf, uint32_t count);

static void config_pin(const struct sdio_config *cfg, const void *port,
		       uint8_t pin)
{
	gpio_stm32_clock_enable(port);
	gpio_stm32_pin_configure(port, pin, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, cfg->af);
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
	return sdio_stm32_init(cfg->base);
}

static int block_read(const struct device *dev, uint32_t block, void *buf,
		      uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	return sdio_stm32_read(cfg->base, block, buf, count);
}

static int block_write(const struct device *dev, uint32_t block,
		       const void *buf, uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	return sdio_stm32_write(cfg->base, block, buf, count);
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


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 SDIO backend (polling, 4-bit when supported).
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


#define SD_BLOCK_SIZE 512U
#define SD_TIMEOUT 1000000U

#ifndef SDIO_DCTRL_DPSM
#define SDIO_DCTRL_DPSM (1U << 11)
#endif

static uint32_t sd_rca;

static void sd_delay(volatile uint32_t n)
{
	while (n--)
		__asm volatile("nop");
}

static void sd_clock(uint32_t div, int wide)
{
	uint32_t clk = (div & 0xFFU) | SDIO_CLKCR_CLKEN;
	if (wide)
		clk |= SDIO_CLKCR_WIDBUS_0;
	((SDIO_TypeDef *)SDIO)->CLKCR = clk;
}

static int sd_wait_cmd(SDIO_TypeDef *sdio)
{
	for (uint32_t i = 0; i < SD_TIMEOUT; i++) {
		uint32_t sta = sdio->STA;
		if (sta & (SDIO_STA_CMDREND | SDIO_STA_CCRCFAIL |
			   SDIO_STA_CTIMEOUT))
			return (int)sta;
	}
	return SDIO_STA_CTIMEOUT;
}

static int sd_cmd(SDIO_TypeDef *sdio, uint8_t cmd, uint32_t arg, uint8_t resp)
{
	sdio->ICR = 0xFFFFFFFFU;
	sdio->ARG = arg;
	sdio->CMD = (uint32_t)cmd | ((uint32_t)resp << 6) | SDIO_CMD_CPSMEN;
	uint32_t sta = (uint32_t)sd_wait_cmd(sdio);
	sdio->ICR = 0xFFFFFFFFU;
	return (sta & (SDIO_STA_CCRCFAIL | SDIO_STA_CTIMEOUT)) ? -1 : 0;
}

static int sd_acmd(SDIO_TypeDef *sdio, uint8_t cmd, uint32_t arg, uint8_t resp)
{
	if (sd_cmd(sdio, 55, sd_rca << 16, 1) != 0)
		return -1;
	return sd_cmd(sdio, cmd, arg, resp);
}

static int sd_wait_data(SDIO_TypeDef *sdio)
{
	for (uint32_t i = 0; i < 2000000U; i++) {
		uint32_t sta = sdio->STA;
		if (sta & (SDIO_STA_DATAEND | SDIO_STA_DCRCFAIL |
			   SDIO_STA_DTIMEOUT))
			return (sta & SDIO_STA_DATAEND) ? 0 : -1;
	}
	return -1;
}

static int sdio_stm32_init(const void *base)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	if (!sdio)
		return -1;
#if defined(STM32F103xE)
	RCC->AHBENR |= RCC_AHBENR_SDIOEN;
#else
	RCC->APB2ENR |= RCC_APB2ENR_SDIOEN;
#endif
	sdio->POWER = SDIO_POWER_PWRCTRL;
	sd_delay(10000);
	sd_clock(90, 0);
	sdio->DTIMER = 0xFFFFF;
	sdio->DLEN = 0;

	if (sd_cmd(sdio, 0, 0, 0) != 0)
		return -1;
	sdio->ICR = 0xFFFFFFFFU;
	if (sd_cmd(sdio, 8, 0x1AA, 1) == 0 &&
	    (sdio->RESP1 & 0xFFFU) != 0x1AAU)
		return -1;

	uint32_t ocr = 0;
	for (uint32_t i = 0; i < 20000U; i++) {
		if (sd_acmd(sdio, 41, 0x40FF8000U, 1) == 0) {
			ocr = sdio->RESP1;
			if (ocr & 0x80000000U)
				break;
		}
		sd_delay(1000);
	}
	if (!(ocr & 0x80000000U))
		return -1;
	if (sd_cmd(sdio, 2, 0, 2) != 0 || sd_cmd(sdio, 3, 0, 1) != 0)
		return -1;
	sd_rca = (sdio->RESP1 >> 16) & 0xFFFFU;
	if (sd_cmd(sdio, 9, sd_rca << 16, 2) != 0 ||
	    sd_cmd(sdio, 7, sd_rca << 16, 1) != 0)
		return -1;
	int wide = sd_acmd(sdio, 6, 2, 1) == 0;
	if (sd_cmd(sdio, 16, SD_BLOCK_SIZE, 1) != 0)
		return -1;
	sd_clock(2, wide);
	return 0;
}

static int sdio_stm32_read(const void *base, uint32_t block, void *buf,
			 uint32_t count)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	uint32_t *p = buf;
	sdio->ICR = 0xFFFFFFFFU;
	if (sd_cmd(sdio, 17, block * SD_BLOCK_SIZE, 1) != 0)
		return -1;
	sdio->DTIMER = 0xFFFFFFFFU;
	sdio->DLEN = count * SD_BLOCK_SIZE;
	sdio->DCTRL = (9U << 4) | SDIO_DCTRL_DPSM | SDIO_DCTRL_DTEN;
	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(sdio->STA & SDIO_STA_RXDAVL)) {
			if (++guard > SD_TIMEOUT)
				return -1;
		}
		*p++ = sdio->FIFO;
	}
	int ret = sd_wait_data(sdio);
	sdio->ICR = 0xFFFFFFFFU;
	return ret;
}

static int sdio_stm32_write(const void *base, uint32_t block, const void *buf,
			  uint32_t count)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	const uint32_t *p = buf;
	sdio->ICR = 0xFFFFFFFFU;
	if (sd_cmd(sdio, 24, block * SD_BLOCK_SIZE, 1) != 0)
		return -1;
	sdio->DTIMER = 0xFFFFFFFFU;
	sdio->DLEN = count * SD_BLOCK_SIZE;
	sdio->DCTRL = (9U << 4) | SDIO_DCTRL_DTDIR | SDIO_DCTRL_DPSM |
		      SDIO_DCTRL_DTEN;
	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(sdio->STA & SDIO_STA_TXDAVL)) {
			if (++guard > SD_TIMEOUT)
				return -1;
		}
		sdio->FIFO = *p++;
	}
	int ret = sd_wait_data(sdio);
	sdio->ICR = 0xFFFFFFFFU;
	return ret;
}
