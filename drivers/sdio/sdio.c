/*
 * Portable SDIO block driver backed by the selected SoC.
 * SPDX-License-Identifier: MIT
 */
#include "sdio.h"
#include "clock.h"
#include "soc.h"

#include "gpio.h"
#include <stdio.h>
static int sdio_stm32_init(const void *base, struct sdio_data *data);
static int sdio_stm32_read(const void *base, struct sdio_data *data,
			   uint32_t block, void *buf, uint32_t count);
static int sdio_stm32_write(const void *base, struct sdio_data *data,
			    uint32_t block, const void *buf, uint32_t count);

static int config_pin(const struct sdio_config *cfg, const void *port,
		      uint8_t pin)
{
	if (!cfg || !port || gpio_stm32_clock_enable(port) != 0)
		return -1;
	return gpio_stm32_pin_configure(port, pin, GPIO_STM32_AF_PP,
				GPIO_STM32_NOPULL, cfg->af);
}

int sdio_device_init(const struct device *dev)
{
	const struct sdio_config *cfg = dev->config;
	struct sdio_data *data = dev->data;
	if (!cfg || !data || !cfg->base)
		return -1;
	if (config_pin(cfg, cfg->d0_port, cfg->d0_pin) != 0 ||
	    config_pin(cfg, cfg->d1_port, cfg->d1_pin) != 0 ||
	    config_pin(cfg, cfg->d2_port, cfg->d2_pin) != 0 ||
	    config_pin(cfg, cfg->d3_port, cfg->d3_pin) != 0 ||
	    config_pin(cfg, cfg->ck_port, cfg->ck_pin) != 0 ||
	    config_pin(cfg, cfg->cmd_port, cfg->cmd_pin) != 0)
		return -1;
	return sdio_stm32_init(cfg->base, data);
}

static int block_geometry(const struct device *dev, uint32_t *block_size,
			  uint32_t *block_count)
{
	const struct sdio_data *data;

	if (!dev || !dev->data || !block_size || !block_count)
		return -1;
	data = (const struct sdio_data *)dev->data;
	if (!data->block_count)
		return -1;
	*block_size = 512U;
	*block_count = data->block_count;
	return 0;
}

static int block_read(const struct device *dev, uint32_t block, void *buf,
		      uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	if (!cfg || !dev->data)
		return -1;
	return sdio_stm32_read(cfg->base, (struct sdio_data *)dev->data,
			       block, buf, count);
}

static int block_write(const struct device *dev, uint32_t block,
		       const void *buf, uint32_t count)
{
	const struct sdio_config *cfg = dev->config;
	if (!cfg || !dev->data)
		return -1;
	return sdio_stm32_write(cfg->base, (struct sdio_data *)dev->data,
				block, buf, count);
}

static int block_erase(const struct device *dev, uint32_t block,
		       uint32_t count)
{
	(void)dev;
	(void)block;
	(void)count;
	return -1;
}

const struct block_api sdio_block_api = {
	.get_geometry = block_geometry,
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

static void sd_delay(volatile uint32_t n)
{
	while (n--)
		__asm volatile("nop");
}

static void sd_clock(SDIO_TypeDef *sdio, uint32_t div, int wide)
{
	uint32_t clk = (div & 0xFFU) | SDIO_CLKCR_CLKEN;
	if (wide)
		clk |= SDIO_CLKCR_WIDBUS_0;
	sdio->CLKCR = clk;
}

static int sd_wait_cmd(SDIO_TypeDef *sdio)
{
	for (uint32_t i = 0; i < SD_TIMEOUT; i++) {
		uint32_t sta = sdio->STA;
		if (sta & (SDIO_STA_CMDREND | SDIO_STA_CMDSENT | SDIO_STA_CCRCFAIL |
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
        /* CMDSENT can assert while the command is still active. Do not start
         * the next SD command until the peripheral releases the command path. */
        uint32_t idle_timeout = SD_TIMEOUT;
        while ((sdio->STA & SDIO_STA_CMDACT) && idle_timeout--)
                ;
        if (sdio->STA & SDIO_STA_CMDACT)
                sta |= SDIO_STA_CTIMEOUT;
        sdio->ICR = 0xFFFFFFFFU;
        if (sta & (SDIO_STA_CCRCFAIL | SDIO_STA_CTIMEOUT)) {
                if (cmd == 8U || cmd == 55U || cmd == 41U)
                        printf("[sdio] CMD%u failed STA=0x%08lx\n", cmd,
                               (unsigned long)sta);
                return -1;
        }
        if (resp == 0U)
                return (sta & SDIO_STA_CMDSENT) ? 0 : -1;
        return (sta & SDIO_STA_CMDREND) ? 0 : -1;
}

static int sd_acmd(SDIO_TypeDef *sdio, const struct sdio_data *data,
                   uint8_t cmd, uint32_t arg, uint8_t resp)
{
        if (sd_cmd(sdio, 55, data->rca << 16, 1) != 0)
                return -20;
        return sd_cmd(sdio, cmd, arg, resp) == 0 ? 0 : -21;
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

static int sdio_stm32_init(const void *base, struct sdio_data *data)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	if (!sdio || !data)
		return -1;
	data->rca = 0;
	data->block_count = 0;
	data->high_capacity = 0;
#if defined(STM32F103xE)
	RCC->AHBENR |= RCC_AHBENR_SDIOEN;
        (void)RCC->AHBENR;
#else
	RCC->APB2ENR |= RCC_APB2ENR_SDIOEN;
        (void)RCC->APB2ENR;
#endif
#if !defined(STM32F103xE)
	RCC->APB2RSTR |= RCC_APB2RSTR_SDIORST;
	__DSB();
	RCC->APB2RSTR &= ~RCC_APB2RSTR_SDIORST;
	(void)RCC->APB2RSTR;
	__DSB();
#endif
        sdio->CLKCR = 0;
        sdio->POWER = SDIO_POWER_PWRCTRL;
        clock_delay_us(10000);
        sd_clock(sdio, 118, 0);
        clock_delay_us(10000);
        sdio->DTIMER = 0xFFFFF;
	sdio->DLEN = 0;

	if (sd_cmd(sdio, 0, 0, 0) != 0)
		return -10;
	sdio->ICR = 0xFFFFFFFFU;
	uint32_t acmd41_arg = 0x00FF8000U;
        if (sd_cmd(sdio, 8, 0x1AA, 1) == 0) {
                if ((sdio->RESP1 & 0xFFFU) != 0x1AAU)
                        return -1;
                acmd41_arg |= 0x40000000U;
        }

        uint32_t ocr = 0;
        for (uint32_t i = 0; i < 20000U; i++) {
                /* A missing ACMD response is a bus/device error, not busy. */
                int acmd_ret = sd_acmd(sdio, data, 41, acmd41_arg, 1);
                if (acmd_ret != 0)
                        return acmd_ret;
                ocr = sdio->RESP1;
                if (ocr & 0x80000000U)
                        break;
                sd_delay(1000);
        }
        if (!(ocr & 0x80000000U))
		return -13;
	data->high_capacity = (ocr & (1U << 30)) != 0U;
	if (sd_cmd(sdio, 2, 0, 2) != 0 || sd_cmd(sdio, 3, 0, 1) != 0)
		return -1;
	data->rca = (sdio->RESP1 >> 16) & 0xFFFFU;
	if (sd_cmd(sdio, 9, data->rca << 16, 2) != 0)
		return -1;
	if (data->high_capacity) {
		uint32_t c_size = ((sdio->RESP2 & 0x3FU) << 16) |
				  (sdio->RESP3 >> 16);
		uint64_t blocks = ((uint64_t)c_size + 1U) * 1024U;
		if (blocks > UINT32_MAX)
			return -1;
		data->block_count = (uint32_t)blocks;
	} else {
		uint32_t read_bl_len = (sdio->RESP2 >> 16) & 0xFU;
		uint32_t c_size = ((sdio->RESP2 & 0x3FFU) << 2) |
				  (sdio->RESP3 >> 30);
		uint32_t c_size_mult = (sdio->RESP3 >> 15) & 0x7U;
		uint64_t bytes = ((uint64_t)c_size + 1U) *
				 (1ULL << (c_size_mult + 2U)) *
				 (1ULL << read_bl_len);
		uint64_t blocks = bytes / SD_BLOCK_SIZE;
		if (!blocks || blocks > UINT32_MAX)
			return -1;
		data->block_count = (uint32_t)blocks;
	}
	if (sd_cmd(sdio, 7, data->rca << 16, 1) != 0)
		return -1;
	int wide = sd_acmd(sdio, data, 6, 2, 1) == 0;
	if (!data->high_capacity &&
	    sd_cmd(sdio, 16, SD_BLOCK_SIZE, 1) != 0)
		return -1;
	sd_clock(sdio, 2, wide);
	return 0;
}

static int sd_block_argument(const struct sdio_data *data, uint32_t block,
			     uint32_t *argument)
{
	if (!data || !argument || block >= data->block_count)
		return -1;
	if (data->high_capacity) {
		*argument = block;
		return 0;
	}
	if (block > UINT32_MAX / SD_BLOCK_SIZE)
		return -1;
	*argument = block * SD_BLOCK_SIZE;
	return 0;
}

static int sdio_stm32_read(const void *base, struct sdio_data *data,
			   uint32_t block, void *buf, uint32_t count)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	uint32_t *p = (uint32_t *)buf;
	uint32_t argument;
	if (!sdio || !data || (count && !buf) ||
	    count > UINT32_MAX / SD_BLOCK_SIZE || block > data->block_count ||
	    count > data->block_count - block)
		return -1;
	if (!count)
		return 0;
	if (sd_block_argument(data, block, &argument) != 0)
		return -1;
	sdio->ICR = 0xFFFFFFFFU;
	if (sd_cmd(sdio, count > 1U ? 18U : 17U, argument, 1) != 0)
		return -1;
	sdio->DTIMER = 0xFFFFFFFFU;
	sdio->DLEN = count * SD_BLOCK_SIZE;
	sdio->DCTRL = (9U << 4) | SDIO_DCTRL_DPSM | SDIO_DCTRL_DTEN;
	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(sdio->STA & SDIO_STA_RXDAVL)) {
			if (++guard > SD_TIMEOUT) {
				sdio->DCTRL = 0;
				sdio->ICR = 0xFFFFFFFFU;
				if (count > 1U)
					(void)sd_cmd(sdio, 12, 0, 3);
				return -1;
			}
		}
		*p++ = sdio->FIFO;
	}
	int ret = sd_wait_data(sdio);
	if (count > 1U && sd_cmd(sdio, 12, 0, 3) != 0)
		ret = -1;
	sdio->DCTRL = 0;
	sdio->ICR = 0xFFFFFFFFU;
	return ret;
}

static int sdio_stm32_write(const void *base, struct sdio_data *data,
			    uint32_t block, const void *buf, uint32_t count)
{
	SDIO_TypeDef *sdio = (SDIO_TypeDef *)base;
	const uint32_t *p = (const uint32_t *)buf;
	uint32_t argument;
	if (!sdio || !data || (count && !buf) ||
	    count > UINT32_MAX / SD_BLOCK_SIZE || block > data->block_count ||
	    count > data->block_count - block)
		return -1;
	if (!count)
		return 0;
	if (sd_block_argument(data, block, &argument) != 0)
		return -1;
	sdio->ICR = 0xFFFFFFFFU;
	if (sd_cmd(sdio, count > 1U ? 25U : 24U, argument, 1) != 0)
		return -1;
	sdio->DTIMER = 0xFFFFFFFFU;
	sdio->DLEN = count * SD_BLOCK_SIZE;
	sdio->DCTRL = (9U << 4) | SDIO_DCTRL_DTDIR | SDIO_DCTRL_DPSM |
		      SDIO_DCTRL_DTEN;
	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(sdio->STA & SDIO_STA_TXDAVL)) {
			if (++guard > SD_TIMEOUT) {
				sdio->DCTRL = 0;
				sdio->ICR = 0xFFFFFFFFU;
				if (count > 1U)
					(void)sd_cmd(sdio, 12, 0, 3);
				return -1;
			}
		}
		sdio->FIFO = *p++;
	}
	int ret = sd_wait_data(sdio);
	if (count > 1U && sd_cmd(sdio, 12, 0, 3) != 0)
		ret = -1;
	sdio->DCTRL = 0;
	sdio->ICR = 0xFFFFFFFFU;
	return ret;
}
