# Peripheral inventory and board mapping

Portable drivers live in `drivers/` and consume board records from
`drivers/core/driver_config.h`; register-level differences live in `soc/`.
The complete pin tables are in `docs/manual/src/04_board_soc.md` and the CHM manual.

## STM32F103 Z100 Mini

LED0 PB5, LED1 PE5; KEY0 PE4, KEY1 PE3, WK_UP PA0; USART1 PA9/PA10; SPI2
PB13/14/15; W25Q64 CS PB12; 24C02 PB6/PB7; SDIO PC8–PC12/PD2; nRF24L01
CS PG7/CE PG8/IRQ PG6; USB PA11/PA12; FSMC LCD NE4 PG12 and RS A16; XPT2046
PB1/PB2/PF9/PF11/PF10; RTC LSE.

## STM32F407 T100

LED0 PF9, LED1 PF10; KEY0 PE4, KEY1 PE3, WK_UP PA0; USART1 PA9/PA10 AF7;
SPI1 PB3/4/5 AF5; W25Q16 CS PB14; 24C02 PB8/PB9; SDIO PC8–PC12/PD2 AF12;
nRF24L01 CE PG6/CS PG7/IRQ PG8; USB PA11/PA12 AF10; FSMC LCD NE4 PG12 and
RS A6 PF12, BL PB15; XPT2046 PB0/PB2/PF11/PC13/PB1; RTC LSE.

## STC89C51 / STC89C52

LED P2.0 active low; key P3.2; UART P3.1/P3.0; 11.0592 MHz crystal.
STC89C51: 4 KiB flash / 128 B RAM. STC89C52: 8 KiB flash / 256 B RAM.
The 8051 kernel configurations (FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread) are
build/link validated with relaxed limits and are not flash-fit for the stock
parts.

## Notes

* The LCD connector exposes a 16-bit FSMC bus; the schematic does not name the
  panel controller. The driver uses the common ILI9341 command set.
* F407 touch MISO is PB2/BOOT1; keep BOOT1 low at reset.
* The F407 OTG FS controller has a low-level clock/pin driver, but the DWC2
  device-stack port is not yet integrated; USB stack builds currently target the
  F103 FS device controller.
* The F407 pin map in `boards/arm/stm32/f407t100/board_cfg.h` was checked
  against the PuZhong F407-Dingtong-T100 development board schematic PDF:
  USART1 PA9/PA10, SPI1
  PB3/PB4/PB5, flash CS PB14, I2C1 PB8/PB9, SDIO PC8-PC12/PD2, nRF24L01
  CE/CS/IRQ PG6/PG7/PG8, LCD FSMC NE4 PG12 with RS PF12 and BL PB15, touch
  PB0/PB2/PF11/PC13/PB1, USB FS PA11/PA12.
* WWDG and ADC have no external wiring on either board.  The ADC self-test
  reads internal VREFINT (channel 17), so it can run without a signal source;
  the WWDG self-test only verifies registration and never starts the watchdog.
* STC12/STC15/STC32G directories contain extension notes; only STC89C52 is
  built and validated.
