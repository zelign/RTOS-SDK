/*
 * FSMC 16-bit LCD bus + ILI9341 panel driver for the Z100 Mini.
 *
 * The schematic exposes a 16-bit FSMC connector: D0..D15, NWE, NOE, NE4 and
 * A16 as the command/data select.  The panel controller is assumed to be an
 * ILI9341-class controller (the common 2.8" panel for this board family).
 *
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include <stm32f1xx.h>

#define LCD_BCR (1U << 0) | (1U << 4) | (1U << 12)
#define LCD_BTR 0x00000A0AU
#define LCD_CMD_ADDR (*(volatile uint16_t *)BOARD_LCD_BASE_ADDR)
#define LCD_DATA_ADDR (*(volatile uint16_t *)BOARD_LCD_RS_ADDR)

#define ILI9341_SWRESET 0x01
#define ILI9341_SLPOUT 0x11
#define ILI9341_DISPON 0x29
#define ILI9341_CASET 0x2A
#define ILI9341_PASET 0x2B
#define ILI9341_RAMWR 0x2C
#define ILI9341_MADCTL 0x36
#define ILI9341_PIXFMT 0x3A

static void lcd_gpio_init(void)
{
	RCC->AHBENR |= RCC_AHBENR_FSMCEN;
	gpio_f1_clock_enable(GPIOD);
	gpio_f1_clock_enable(GPIOE);
	gpio_f1_clock_enable(GPIOG);

	/* D0..D15, NOE, NWE, A16 and NE4 as alternate function outputs. */
	GPIOD->CRL = (GPIOD->CRL & 0x00000000U) | 0xBBBBBBBBU;
	GPIOD->CRH = (GPIOD->CRH & 0x00000000U) | 0xBBBBBBBBU;
	GPIOE->CRL = 0xBBBBBBBBU;
	GPIOE->CRH = 0xBBBBBBBBU;
	GPIOG->CRH = (GPIOG->CRH & ~(0xFFU << 16)) | (0xBBU << 16);
}

static void lcd_bus_init(void)
{
	lcd_gpio_init();
	FSMC_Bank1->BTCR[6] = LCD_BCR; /* BCR4: NE4, 16-bit, write enable */
	FSMC_Bank1->BTCR[7] = LCD_BTR; /* BTR4 */
	FSMC_Bank1E->BWTR[3] = LCD_BTR;
}

static void lcd_write_cmd(uint8_t cmd)
{
	LCD_CMD_ADDR = cmd;
}

static void lcd_write_data(uint16_t data)
{
	LCD_DATA_ADDR = data;
}

static void lcd_delay(volatile uint32_t loops)
{
	while (loops--)
		__asm volatile("nop");
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
	lcd_write_cmd(ILI9341_CASET);
	lcd_write_data(x0 >> 8);
	lcd_write_data(x0 & 0xFF);
	lcd_write_data(x1 >> 8);
	lcd_write_data(x1 & 0xFF);
	lcd_write_cmd(ILI9341_PASET);
	lcd_write_data(y0 >> 8);
	lcd_write_data(y0 & 0xFF);
	lcd_write_data(y1 >> 8);
	lcd_write_data(y1 & 0xFF);
	lcd_write_cmd(ILI9341_RAMWR);
}

static int lcd_init(void)
{
	lcd_bus_init();
	const struct device *gpio_dev = device_get_binding("gpio");
	const struct gpio_api *gpio = (const struct gpio_api *)gpio_dev->api;
	gpio_f1_clock_enable(BOARD_LCD_BL_PORT);
	gpio->configure(BOARD_LCD_BL_PORT, BOARD_LCD_BL_PIN, GPIO_F1_OUT_2MHZ,
			GPIO_F1_CNF_PP);
	gpio->set(BOARD_LCD_BL_PORT, BOARD_LCD_BL_PIN, 1);

	lcd_write_cmd(ILI9341_SWRESET);
	lcd_delay(50000);
	lcd_write_cmd(ILI9341_SLPOUT);
	lcd_delay(50000);
	lcd_write_cmd(ILI9341_PIXFMT);
	lcd_write_data(0x55); /* RGB565 */
	lcd_write_cmd(ILI9341_MADCTL);
	lcd_write_data(0x48);
	lcd_write_cmd(ILI9341_DISPON);
	lcd_delay(50000);
	return 0;
}

static void lcd_fill(uint16_t color)
{
	lcd_set_window(0, 0, 239, 319);
	for (uint32_t i = 0; i < 240U * 320U; i++)
		lcd_write_data(color);
}

static void lcd_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
	if (x >= 240 || y >= 320)
		return;
	lcd_set_window(x, y, x, y);
	lcd_write_data(color);
}

static const struct display_api lcd_api = {
	.init = lcd_init,
	.fill = lcd_fill,
	.draw_pixel = lcd_draw_pixel,
};

static int lcd_dev_init(const struct device *dev)
{
	(void)dev;
	return lcd_init();
}

DEVICE_DEFINE(lcd, "z100mini-lcd", lcd_dev_init, NULL, NULL, &lcd_api,
	      DEVICE_INIT_POST_KERNEL);
