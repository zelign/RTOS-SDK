/*
 * F407 T100 device instances.
 * SPDX-License-Identifier: MIT
 */
#include "autoconfig.h"
#include "device.h"
#include "driver_config.h"
#include "board_cfg.h"
#include "led.h"
#include "key.h"
#include "usart.h"
#include "spi.h"
#include "nor_flash.h"
#include "i2c.h"
#include "sdio.h"
#include "nrf24.h"
#include "lcd.h"
#include "touch.h"
#include "rtc.h"
#include "usb_dc.h"
#include "wwdg.h"
#include "adc.h"
#include "soc.h"

#include "gpio.h"
#define BOARD_CFG_UNUSED __attribute__((unused))

static const struct led_config led0_cfg BOARD_CFG_UNUSED = { BOARD_LED0_PORT, BOARD_LED0_PIN, BOARD_LED_ACTIVE_LOW };
static const struct led_config led1_cfg BOARD_CFG_UNUSED = { BOARD_LED1_PORT, BOARD_LED1_PIN, BOARD_LED_ACTIVE_LOW };
static const struct key_config key0_cfg BOARD_CFG_UNUSED = { BOARD_KEY0_PORT, BOARD_KEY0_PIN, 1, 1 };
static const struct key_config key1_cfg BOARD_CFG_UNUSED = { BOARD_KEY1_PORT, BOARD_KEY1_PIN, 1, 1 };
static const struct key_config key_up_cfg BOARD_CFG_UNUSED = { BOARD_KEY_UP_PORT, BOARD_KEY_UP_PIN, 0, 0 };
static const struct uart_config uart1_cfg BOARD_CFG_UNUSED = {
	BOARD_UART1, BOARD_UART1_TX_PORT, BOARD_UART1_TX_PIN, BOARD_UART1_TX_AF,
	BOARD_UART1_RX_PORT, BOARD_UART1_RX_PIN, BOARD_UART1_RX_AF,
	BOARD_PCLK2_HZ, 0
};
static const struct spi_config spi1_cfg BOARD_CFG_UNUSED = {
	BOARD_SPI1, BOARD_SPI1_SCK_PORT, BOARD_SPI1_SCK_PIN, BOARD_SPI1_SCK_AF,
	BOARD_SPI1_MISO_PORT, BOARD_SPI1_MISO_PIN, BOARD_SPI1_MISO_AF,
	BOARD_SPI1_MOSI_PORT, BOARD_SPI1_MOSI_PIN, BOARD_SPI1_MOSI_AF, 4, BOARD_PCLK2_HZ
};
static const struct flash_config flash_cfg BOARD_CFG_UNUSED = {
	"spi1", BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN,
	BOARD_FLASH_JEDEC, BOARD_FLASH_SIZE, BOARD_FLASH_SECTOR
};
static const struct i2c_config i2c_cfg BOARD_CFG_UNUSED = {
	BOARD_EEPROM_SCL_PORT, BOARD_EEPROM_SCL_PIN,
	BOARD_EEPROM_SDA_PORT, BOARD_EEPROM_SDA_PIN, 18
};
static const struct eeprom_config eeprom_cfg BOARD_CFG_UNUSED = { "i2c1", BOARD_EEPROM_ADDR, BOARD_EEPROM_SIZE };
static const struct sdio_config sdio_cfg BOARD_CFG_UNUSED = {
	BOARD_SDIO,
	BOARD_SDIO_D0_PORT, BOARD_SDIO_D0_PIN,
	BOARD_SDIO_D1_PORT, BOARD_SDIO_D1_PIN,
	BOARD_SDIO_D2_PORT, BOARD_SDIO_D2_PIN,
	BOARD_SDIO_D3_PORT, BOARD_SDIO_D3_PIN,
	BOARD_SDIO_CK_PORT, BOARD_SDIO_CK_PIN,
	BOARD_SDIO_CMD_PORT, BOARD_SDIO_CMD_PIN, BOARD_SDIO_AF
};
static struct sdio_data sd0_data BOARD_CFG_UNUSED;
static const struct nrf24_config nrf_cfg BOARD_CFG_UNUSED = {
	"spi1", BOARD_NRF_CS_PORT, BOARD_NRF_CS_PIN,
	BOARD_NRF_CE_PORT, BOARD_NRF_CE_PIN,
	BOARD_NRF_IRQ_PORT, BOARD_NRF_IRQ_PIN
};
static const struct touch_config touch_cfg BOARD_CFG_UNUSED = {
	BOARD_TOUCH_SCK_PORT, BOARD_TOUCH_SCK_PIN,
	BOARD_TOUCH_MISO_PORT, BOARD_TOUCH_MISO_PIN,
	BOARD_TOUCH_MOSI_PORT, BOARD_TOUCH_MOSI_PIN,
	BOARD_TOUCH_CS_PORT, BOARD_TOUCH_CS_PIN,
	BOARD_TOUCH_PEN_PORT, BOARD_TOUCH_PEN_PIN
};

static void board_fsmc_pins_init(void)
{
	gpio_stm32_clock_enable(GPIOD);
	gpio_stm32_clock_enable(GPIOE);
	gpio_stm32_clock_enable(GPIOF);
	gpio_stm32_clock_enable(GPIOG);
	const uint8_t d_pins[] = {0, 1, 4, 5, 8, 9, 10, 14, 15};
	for (unsigned i = 0; i < sizeof(d_pins); i++)
		gpio_stm32_pin_configure(GPIOD, d_pins[i], GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 12);
	for (int p = 7; p < 16; p++)
		gpio_stm32_pin_configure(GPIOE, p, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 12);
	gpio_stm32_pin_configure(GPIOF, 12, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 12);
	gpio_stm32_pin_configure(GPIOG, 12, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 12);
}

static const struct lcd_config lcd_cfg BOARD_CFG_UNUSED = {
	BOARD_LCD_CMD_ADDR, BOARD_LCD_DATA_ADDR, BOARD_LCD_BL_PORT,
	BOARD_LCD_BL_PIN, BOARD_LCD_BCR, BOARD_LCD_BTR, board_fsmc_pins_init
};
static const struct rtc_config rtc_cfg BOARD_CFG_UNUSED = { RTC };
static const struct usb_dc_config usb_cfg BOARD_CFG_UNUSED = { BOARD_USB };
static const struct wwdg_config wwdg_cfg BOARD_CFG_UNUSED = { WWDG, BOARD_PCLK1_HZ };
static const struct adc_config adc_cfg BOARD_CFG_UNUSED = { ADC1, BOARD_PCLK2_HZ };

#if defined(CONFIG_LED)
DEVICE_DEFINE(led0, BOARD_LED0_DEV_NAME, led_device_init, &led0_cfg, NULL, &led_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_LED)
DEVICE_DEFINE(led1, BOARD_LED1_DEV_NAME, led_device_init, &led1_cfg, NULL, &led_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_KEY)
DEVICE_DEFINE(key0, BOARD_KEY0_DEV_NAME, key_device_init, &key0_cfg, NULL, &key_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_KEY)
DEVICE_DEFINE(key1, BOARD_KEY1_DEV_NAME, key_device_init, &key1_cfg, NULL, &key_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_KEY)
DEVICE_DEFINE(key_up, BOARD_KEY_UP_DEV_NAME, key_device_init, &key_up_cfg, NULL, &key_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_USART)
DEVICE_DEFINE(uart1, "uart1", uart_device_init, &uart1_cfg, NULL, &uart_api, DEVICE_INIT_PRE_KERNEL);
#endif
#if defined(CONFIG_SPI)
DEVICE_DEFINE(spi1, "spi1", spi_device_init, &spi1_cfg, NULL, &spi_api, DEVICE_INIT_PRE_KERNEL);
#endif
#if defined(CONFIG_FLASH)
DEVICE_DEFINE(w25q16, "w25q16", flash_device_init, &flash_cfg, NULL, &flash_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_FLASH)
DEVICE_DEFINE(w25q16_block, "flash0", flash_device_init, &flash_cfg, NULL, &flash_block_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_I2C)
DEVICE_DEFINE(i2c1, "i2c1", i2c_device_init, &i2c_cfg, NULL, &i2c_api, DEVICE_INIT_PRE_KERNEL);
#endif
#if defined(CONFIG_I2C)
DEVICE_DEFINE(eeprom, "eeprom", eeprom_device_init, &eeprom_cfg, NULL, NULL, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_SDIO)
DEVICE_DEFINE(sd0, "sd0", sdio_device_init, &sdio_cfg, &sd0_data, &sdio_block_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_NRF24L01)
DEVICE_DEFINE(nrf24, "nrf24", nrf24_device_init, &nrf_cfg, NULL, &nrf24_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_LCD_FSMC)
DEVICE_DEFINE(lcd, "lcd", lcd_device_init, &lcd_cfg, NULL, &display_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_TOUCH_XPT2046)
DEVICE_DEFINE(touch, "touch", touch_device_init, &touch_cfg, NULL, &touch_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_RTC)
DEVICE_DEFINE(rtc, "rtc", rtc_device_init, &rtc_cfg, NULL, &rtc_api, DEVICE_INIT_PRE_KERNEL);
#endif
#if defined(CONFIG_USB_DC)
DEVICE_DEFINE(usb_dc, "usb-dc", usb_dc_device_init, &usb_cfg, NULL, &usb_dc_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_WWDG)
DEVICE_DEFINE(wwdg, "wwdg", wwdg_device_init, &wwdg_cfg, NULL, &wwdg_api, DEVICE_INIT_POST_KERNEL);
#endif
#if defined(CONFIG_ADC)
DEVICE_DEFINE(adc, "adc", adc_device_init, &adc_cfg, NULL, &adc_api, DEVICE_INIT_PRE_KERNEL);
#endif
