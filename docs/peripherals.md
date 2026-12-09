# Z100 Mini peripheral inventory and drivers

Source: `~/PC_DATA/普中F103-准端-Z100Mini开发板资料/2--开发板原理图/普中F103-准端-Z100Mini开发板原理图.pdf`
(MCU: STM32F103ZET6, 8 MHz HSE, 32.768 kHz LSE).

| Peripheral | Schematic pins | SDK driver | Kconfig |
| --- | --- | --- | --- |
| LED0 / LED1 | PB5 / PE5, active low | `drivers/led/led_f1.c` | `CONFIG_LED` |
| KEY0 / KEY1 / WK_UP | PE4 / PE3 active low, PA0 active high | `drivers/key/key_f1.c` | `CONFIG_KEY` |
| USART1 (CH340C bridge) | PA9 TX, PA10 RX | `drivers/usart/usart_f1.c` | `CONFIG_USART` |
| Native USB FS device | PA11 D-, PA12 D+ | `drivers/usb_dc/usb_dc_stm32f1.c` + `lib/usb/*` | `CONFIG_USB_DC`, `CONFIG_USB` |
| W25Q64 SPI NOR | CS PB12, SCK PB13, MISO PB14, MOSI PB15 | `drivers/flash/flash_f1.c` | `CONFIG_FLASH`, `CONFIG_W25Q64` |
| 24C02 EEPROM | SCL PB6, SDA PB7 | `drivers/i2c/i2c_f1.c`, `eeprom_24c02.c` | `CONFIG_I2C` |
| microSD / TF | D0 PC8, D1 PC9, D2 PC10, D3 PC11, CK PC12, CMD PD2 | `drivers/sdio/sdio_f1.c` | `CONFIG_SDIO` |
| nRF24L01+ | CSN PG7, CE PG8, IRQ PG6, shared SPI2 | `drivers/nrf24/nrf24l01.c` | `CONFIG_NRF24L01` |
| FSMC LCD | D0..D15, NWE PD5, NOE PD4, NE4 PG12, A16 PD11, BL PB0 | `drivers/lcd/lcd_fsmc.c` | `CONFIG_LCD_FSMC` |
| Resistive touch (XPT2046) | SCK PB1, MISO PB2, MOSI PF9, CS PF11, PEN PF10 | `drivers/touch/xpt2046.c` | `CONFIG_TOUCH_XPT2046` |
| RTC | LSE 32.768 kHz | `drivers/rtc/rtc_f1.c` | `CONFIG_RTC` |

## Notes and limitations

* The LCD connector exposes a 16-bit FSMC bus; the schematic does not name the
  panel controller. The driver uses the common ILI9341 command set. If the
  fitted panel uses another controller, only `drivers/lcd/lcd_fsmc.c` needs a
  controller-specific init sequence.
* Touch MISO is on PB2, which is also BOOT1. It is usable as a GPIO after boot;
  keep BOOT1 low at reset.
* PA11/PA12 are the USB FS pins. The same pins can be CAN1 in the F103 mux, but
  the schematic has no CAN transceiver/connector, so CAN is not implemented.
* All drivers are register-level and use the ST CMSIS device headers fetched at
  the pinned revisions. Third-party sources are not modified.
* Hardware runtime testing was not possible (no board attached). The validation
  matrix proves compilation/linking for every driver configuration; see
  `docs/validation.md`.
