/*
 * STM32F1 SDIO / TF card driver.
 *
 * The board wires the microSD socket to SDIO (PC8..PC12, PD2).  This driver
 * implements the SD identification sequence and polling 512-byte block I/O.
 * It uses 4-bit mode when the card accepts ACMD6, otherwise 1-bit mode.
 *
 * Hardware runtime testing was not possible in the validation environment;
 * the driver is compiled for every SDIO defconfig.
 *
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include <stm32f1xx.h>

#define SD_BLOCK_SIZE 512U
#define SD_CMD_TIMEOUT 1000000U
#ifndef SDIO_DCTRL_DPSM
#define SDIO_DCTRL_DPSM (1U << 11)
#endif

static uint32_t sd_rca;

static void sd_delay(volatile uint32_t n)
{
	while (n--)
		__asm volatile("nop");
}

static void sd_gpio_init(void)
{
	RCC->AHBENR |= RCC_AHBENR_SDIOEN;
	gpio_f1_clock_enable(GPIOC);
	gpio_f1_clock_enable(GPIOD);

	/* PC8..PC12 alternate function push-pull 50 MHz. */
	GPIOC->CRH = (GPIOC->CRH & ~(0xFFF0FFFFU)) |
		     0xBBB00000U;
	/* PD2 alternate function push-pull 50 MHz. */
	GPIOD->CRL = (GPIOD->CRL & ~(0xF000U)) | 0xB000U;
}

static void sd_clock(uint32_t div, int wide)
{
	uint32_t clk = (div & 0xFFU) | SDIO_CLKCR_CLKEN;
	if (wide)
		clk |= SDIO_CLKCR_WIDBUS_0;
	SDIO->CLKCR = clk;
}

static int sd_wait_cmd(void)
{
	for (uint32_t i = 0; i < SD_CMD_TIMEOUT; i++) {
		uint32_t sta = SDIO->STA;
		if (sta & (SDIO_STA_CMDREND | SDIO_STA_CCRCFAIL |
			   SDIO_STA_CTIMEOUT))
			return sta;
	}
	return SDIO_STA_CTIMEOUT;
}

static int sd_cmd(uint8_t cmd, uint32_t arg, uint8_t resp)
{
	SDIO->ICR = 0xFFFFFFFFU;
	SDIO->ARG = arg;
	SDIO->CMD = (uint32_t)cmd | ((uint32_t)resp << 6) |
		    SDIO_CMD_CPSMEN;
	uint32_t sta = sd_wait_cmd();
	SDIO->ICR = 0xFFFFFFFFU;
	if (sta & (SDIO_STA_CCRCFAIL | SDIO_STA_CTIMEOUT))
		return -1;
	return 0;
}

static int sd_acmd(uint8_t cmd, uint32_t arg, uint8_t resp)
{
	if (sd_cmd(55, sd_rca << 16, 1) != 0)
		return -1;
	return sd_cmd(cmd, arg, resp);
}

int sd_init(void)
{
	sd_gpio_init();
	SDIO->POWER = SDIO_POWER_PWRCTRL;
	sd_delay(10000);
	sd_clock(90, 0);
	SDIO->DTIMER = 0xFFFFF;
	SDIO->DLEN = 0;

	if (sd_cmd(0, 0, 0) != 0)
		return -1;

	/* CMD8: interface condition, check 2.7-3.6 V and echo pattern. */
	SDIO->ICR = 0xFFFFFFFFU;
	if (sd_cmd(8, 0x1AA, 1) == 0) {
		if ((SDIO->RESP1 & 0xFFFU) != 0x1AAU)
			return -1;
	}

	uint32_t ocr = 0;
	for (uint32_t i = 0; i < 20000U; i++) {
		if (sd_acmd(41, 0x40FF8000U, 1) == 0) {
			ocr = SDIO->RESP1;
			if (ocr & 0x80000000U)
				break;
		}
		sd_delay(1000);
	}
	if (!(ocr & 0x80000000U))
		return -1;

	if (sd_cmd(2, 0, 2) != 0)
		return -1;
	if (sd_cmd(3, 0, 1) != 0)
		return -1;
	sd_rca = (SDIO->RESP1 >> 16) & 0xFFFFU;
	if (sd_cmd(9, sd_rca << 16, 2) != 0)
		return -1;
	if (sd_cmd(7, sd_rca << 16, 1) != 0)
		return -1;

	int wide = 0;
	if (sd_acmd(6, 2, 1) == 0)
		wide = 1;
	if (sd_cmd(16, SD_BLOCK_SIZE, 1) != 0)
		return -1;

	sd_clock(2, wide);
	return 0;
}

static int sd_wait_data(void)
{
	for (uint32_t i = 0; i < 2000000U; i++) {
		uint32_t sta = SDIO->STA;
		if (sta & (SDIO_STA_DATAEND | SDIO_STA_DCRCFAIL |
			   SDIO_STA_DTIMEOUT))
			return (sta & SDIO_STA_DATAEND) ? 0 : -1;
	}
	return -1;
}

int sd_read_blocks(uint32_t block, void *buf, uint32_t count)
{
	uint32_t *p = buf;
	SDIO->ICR = 0xFFFFFFFFU;
	if (sd_cmd(17, block * SD_BLOCK_SIZE, 1) != 0)
		return -1;

	SDIO->DTIMER = 0xFFFFFFFFU;
	SDIO->DLEN = count * SD_BLOCK_SIZE;
	SDIO->DCTRL = (9U << 4) | SDIO_DCTRL_DPSM | SDIO_DCTRL_DTEN;

	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(SDIO->STA & SDIO_STA_RXDAVL)) {
			if (++guard > SD_CMD_TIMEOUT)
				return -1;
		}
		*p++ = SDIO->FIFO;
	}
	int ret = sd_wait_data();
	SDIO->ICR = 0xFFFFFFFFU;
	return ret;
}

int sd_write_blocks(uint32_t block, const void *buf, uint32_t count)
{
	const uint32_t *p = buf;
	SDIO->ICR = 0xFFFFFFFFU;
	if (sd_cmd(24, block * SD_BLOCK_SIZE, 1) != 0)
		return -1;

	SDIO->DTIMER = 0xFFFFFFFFU;
	SDIO->DLEN = count * SD_BLOCK_SIZE;
	SDIO->DCTRL = (9U << 4) | SDIO_DCTRL_DTDIR | SDIO_DCTRL_DPSM |
		      SDIO_DCTRL_DTEN;

	for (uint32_t i = 0; i < count * (SD_BLOCK_SIZE / 4U); i++) {
		uint32_t guard = 0;
		while (!(SDIO->STA & SDIO_STA_TXDAVL)) {
			if (++guard > SD_CMD_TIMEOUT)
				return -1;
		}
		SDIO->FIFO = *p++;
	}
	int ret = sd_wait_data();
	SDIO->ICR = 0xFFFFFFFFU;
	return ret;
}

static int sd_blk_read(uint32_t block, void *buf, uint32_t count)
{
	return sd_read_blocks(block, buf, count);
}

static int sd_blk_write(uint32_t block, const void *buf, uint32_t count)
{
	return sd_write_blocks(block, buf, count);
}

static int sd_blk_erase(uint32_t block, uint32_t count)
{
	(void)block;
	(void)count;
	return 0;
}

static const struct block_api sd_block_api = {
	.block_size = SD_BLOCK_SIZE,
	.block_count = 0,
	.read = sd_blk_read,
	.write = sd_blk_write,
	.erase = sd_blk_erase,
};

static int sd_dev_init(const struct device *dev)
{
	(void)dev;
	return sd_init();
}

DEVICE_DEFINE(sd0, "z100mini-sd0", sd_dev_init, NULL, NULL, &sd_block_api,
	      DEVICE_INIT_POST_KERNEL);
