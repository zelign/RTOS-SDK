# 4. Board and SoC Support

## 4.1 SoC abstraction

The public SoC interface is declared in `soc/include/soc.h`. It hides the
STM32F1/F4 register differences and provides the primitives used by portable
drivers.

| Function | Purpose |
| --- | --- |
| `clock_stm32_init()` | Configure the system PLL and `SystemCoreClock` |
| `clock_stm32_get_hz()` | Return the current core clock |
| `k_busy_wait()` | Busy-wait microsecond delay |
| `gpio_stm32_clock_enable()` | Enable a GPIO port clock |
| `gpio_stm32_pin_configure()` | Configure mode, pull and alternate function |
| `gpio_stm32_pin_set()` / `gpio_stm32_pin_get()` | Write/read a pin |
| `uart_stm32_init()` / `uart_stm32_poll_out()` / `uart_stm32_poll_in()` | Polled UART |
| `spi_stm32_configure()` / `spi_stm32_transceive()` | Polled SPI master |
| `sdio_stm32_init()` / `sdio_stm32_read()` / `sdio_stm32_write()` | SDIO block I/O |
| `fsmc_stm32_init()` | Configure FSMC bank 1 NE4 |
| `rtc_stm32_init()` / `rtc_stm32_get()` / `rtc_stm32_set()` | RTC |
| `usb_dc_stm32_init()` / `usb_dc_stm32_deinit()` | USB device controller clock/pins |

`soc__stm32` is an interface target that exports `soc.h` and the CMSIS
headers. The register-level implementations are merged directly into the
corresponding driver source files (for example `drivers/usart/usart.c` and
`drivers/spi/spi.c`), compiled with `STM32F103xE` or `STM32F407xx`. The
`soc/st/` tree therefore contains CMSIS/register data and the public contract,
not driver functions. Board pin data remains in the board directory.

## 4.2 STM32F103 Z100 Mini

Board directory: `boards/arm/stm32/f103z100mini/`.

| Peripheral | Pins |
| --- | --- |
| LED0 / LED1 | PB5 / PE5 (active low) |
| KEY0 / KEY1 / WK_UP | PE4 / PE3 (active low), PA0 (active high) |
| USART1 | PA9 TX, PA10 RX |
| SPI2 | PB13 SCK, PB14 MISO, PB15 MOSI |
| W25Q64 | CS PB12 on SPI2 |
| 24C02 | PB6 SCL, PB7 SDA |
| SDIO | PC8–PC12, PD2 |
| nRF24L01 | CS PG7, CE PG8, IRQ PG6 on SPI2 |
| USB FS | PA11 D−, PA12 D+ |
| LCD FSMC | 16-bit data, NE4 PG12, RS A16 |
| Touch | PB1 SCK, PB2 MISO, PF9 MOSI, PF11 CS, PF10 PEN |
| RTC | LSE 32.768 kHz |

## 4.3 STM32F407 T100

Board directory: `boards/arm/stm32/f407t100/`.

| Peripheral | Pins |
| --- | --- |
| LED0 / LED1 | PF9 / PF10 (active low) |
| KEY0 / KEY1 / WK_UP | PE4 / PE3 (active low), PA0 (active high) |
| USART1 | PA9 TX, PA10 RX, AF7 |
| SPI1 | PB3 SCK, PB4 MISO, PB5 MOSI, AF5 |
| W25Q16 | CS PB14 on SPI1 |
| 24C02 | PB8 SCL, PB9 SDA |
| SDIO | PC8–PC12, PD2, AF12 |
| nRF24L01 | CE PG6, CS PG7, IRQ PG8 on SPI1 |
| USB FS | PA11 D−, PA12 D+, AF10 |
| LCD FSMC | 16-bit data, NE4 PG12, RS A6 PF12, BL PB15 |
| Touch | PB0 SCK, PB2 MISO, PF11 MOSI, PC13 CS, PB1 PEN |
| RTC | LSE 32.768 kHz |

The LCD panel controller is not named in the schematic. The portable LCD driver
uses the ILI9341 command set; only the controller initialization sequence would
change for a different panel.

## 4.4 STC89C51 and STC89C52

Board directories:

* `boards/8051/c51/stc89c51/`
* `boards/8051/c51/stc89c52/`

| Signal | Pin |
| --- | --- |
| LED | P2.0, active low |
| Key | P3.2 |
| UART | P3.1 TX, P3.0 RX |
| Clock | 11.0592 MHz |

The STC89C51 has 4 KiB code flash and 128 B RAM; the STC89C52 has 8 KiB code
flash and 256 B RAM. Both use the same generic carrier pin mapping and are
built with SDCC and `packihx`.

The 8051 product links FreeRTOS, uC/OS-II, uC/OS-III and RT-Thread Nano. Because
these kernels exceed the small code/RAM budgets of the STC89C5x parts, their
defconfigs set `CONFIG_CODE_SIZE=65536`, `CONFIG_XRAM_SIZE=4096` and
`CONFIG_MODEL="large"` for build/link validation. The generated images are not
flash-fit for a stock STC89C52; a larger 8051 variant or a reduced port is
required for hardware execution. STC32G has been removed from the tree.

## 4.5 Adding a board

1. Create `boards/<arch>/<family>/<board>/` with `board_cfg.h`, `board.c`,
   `board_devices.c`, `board_init.h`, and a linker script (if applicable).
2. Add a Kconfig board choice and `BOARD`, `SOC`, `PRODUCT` defaults.
3. Add the board subdirectory to the family CMakeLists.
4. Add a defconfig for validation.
5. Provide the FreeRTOSConfig/RT-Thread/Kconfig configuration files when the
   board is intended for kernel use.
