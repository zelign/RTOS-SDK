/*
 * Portable FSMC + ILI9341-class LCD driver.
 * SPDX-License-Identifier: MIT
 */
#include "lcd.h"
#include "soc.h"

#include "gpio.h"
#include "clock.h"
static int fsmc_stm32_init(const void *base, uint32_t bcr, uint32_t btr);

#define ILI_SWRESET 0x01
#define ILI_SLPOUT 0x11
#define ILI_DISPON 0x29
#define ILI_CASET 0x2A
#define ILI_PASET 0x2B
#define ILI_RAMWR 0x2C
#define ILI_MADCTL 0x36
#define ILI_PIXFMT 0x3A

static const struct lcd_config *lcd_cfg(const struct device *dev)
{
	return dev->config;
}

static void cmd(const struct lcd_config *cfg, uint8_t c)
{
	*(volatile uint16_t *)cfg->cmd_addr = c;
}
static void data(const struct lcd_config *cfg, uint16_t d)
{
	*(volatile uint16_t *)cfg->data_addr = d;
}
static void window(const struct lcd_config *cfg, uint16_t x0, uint16_t y0,
		   uint16_t x1, uint16_t y1)
{
	cmd(cfg, ILI_CASET);
	data(cfg, x0 >> 8); data(cfg, x0 & 0xFF);
	data(cfg, x1 >> 8); data(cfg, x1 & 0xFF);
	cmd(cfg, ILI_PASET);
	data(cfg, y0 >> 8); data(cfg, y0 & 0xFF);
	data(cfg, y1 >> 8); data(cfg, y1 & 0xFF);
	cmd(cfg, ILI_RAMWR);
}

int lcd_device_init(const struct device *dev)
{
	const struct lcd_config *cfg = dev->config;
	if (cfg->pins_init)
		cfg->pins_init();
	fsmc_stm32_init(NULL, cfg->bcr, cfg->btr);
	gpio_stm32_clock_enable(cfg->bl_port);
	gpio_stm32_pin_configure(cfg->bl_port, cfg->bl_pin, GPIO_STM32_OUTPUT_PP,
			GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_set(cfg->bl_port, cfg->bl_pin, 1);
	cmd(cfg, ILI_SWRESET); clock_delay_us(50000);
	cmd(cfg, ILI_SLPOUT);  clock_delay_us(50000);
	cmd(cfg, ILI_PIXFMT);  data(cfg, 0x55);
	cmd(cfg, ILI_MADCTL);  data(cfg, 0x48);
	cmd(cfg, ILI_DISPON);  clock_delay_us(50000);
	return 0;
}

static int display_init(const struct device *dev)
{
	return lcd_device_init(dev);
}

static void display_fill(const struct device *dev, uint16_t color)
{
	const struct lcd_config *cfg = lcd_cfg(dev);
	window(cfg, 0, 0, 239, 319);
	for (uint32_t i = 0; i < 240U * 320U; i++)
		data(cfg, color);
}

static void display_pixel(const struct device *dev, uint16_t x, uint16_t y,
			  uint16_t color)
{
	const struct lcd_config *cfg = lcd_cfg(dev);
	if (x >= 240 || y >= 320)
		return;
	window(cfg, x, y, x, y);
	data(cfg, color);
}

const struct display_api display_api = {
	.init = display_init,
	.fill = display_fill,
	.draw_pixel = display_pixel,
};


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 FSMC backend for a 16-bit NE4 LCD bus.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


static int fsmc_stm32_init(const void *base, uint32_t bcr, uint32_t btr)
{
	(void)base;
#if defined(STM32F103xE)
	RCC->AHBENR |= RCC_AHBENR_FSMCEN;
	(void)RCC->AHBENR;
#else
	RCC->AHB3ENR |= RCC_AHB3ENR_FSMCEN;
	(void)RCC->AHB3ENR;
#endif
	__asm volatile("dsb" ::: "memory");

	/* Program timing with bank 4 disabled, then enable it last. */
	FSMC_Bank1->BTCR[6] = bcr & ~1U;
	FSMC_Bank1->BTCR[7] = btr;
	FSMC_Bank1E->BWTR[3] = btr;
	__asm volatile("dsb" ::: "memory");
	FSMC_Bank1->BTCR[6] = bcr;
	(void)FSMC_Bank1->BTCR[6];
	__asm volatile("dsb" ::: "memory");
	return 0;
}
