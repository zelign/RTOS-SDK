# 5. Device Model and Portable Drivers

## 5.1 Device contract

`drivers/core/device.h` defines the runtime device:

```c
struct device {
    const char *name;
    const void *config;
    void *data;
    const void *api;
    device_init_fn init;
    enum device_init_level level;
    int initialized;
};
```

`DEVICE_DEFINE()` creates a static instance, exports a pointer in the
`.device` linker section, and registers an initcall. The four levels are
`DEVICE_INIT_EARLY`, `DEVICE_INIT_PRE_KERNEL`, `DEVICE_INIT_POST_KERNEL`, and
`DEVICE_INIT_APPLICATION`.

```c
const struct device *dev = device_get_binding("uart1");
const struct uart_api *api = dev->api;
api->putc(dev, 'A');
```

## 5.2 Driver API conventions

Every callback receives `const struct device *` as its first argument. This
makes multiple instances possible without global state. The API tables are in
`drivers/core/driver_api.h`; board configuration records are in
`drivers/core/driver_config.h`.

| API | Main operations |
| --- | --- |
| `gpio_api` | configure, set, get |
| `uart_api` | init, putc, getc |
| `spi_api` | init, transfer |
| `i2c_api` | write, read |
| `flash_api` | init, JEDEC ID, read, write, erase |
| `block_api` | block read/write/erase |
| `led_api` | set, get |
| `key_api` | pressed |
| `nrf24_api` | register access, send, receive |
| `display_api` | init, fill, draw pixel |
| `touch_api` | init, read |
| `rtc_api` | init, get, set |
| `usb_dc_api` | init, deinit |

## 5.3 Driver catalogue

### 5.3.1 GPIO, LED, key

`drivers/gpio/gpio.c` forwards to the SoC GPIO backend. `led.c` and `key.c`
consume `struct led_config` and `struct key_config`; the board provides one
record per LED/key. LEDs and keys are active-low or active-high according to the
board record.

### 5.3.2 UART

`drivers/usart/usart.c` configures TX as AF push-pull and RX as AF input, then
calls `soc_uart_init()` with the board-supplied APB clock. The first initialized
UART becomes the console used by `putc_usart1()` and the SDK libc.

### 5.3.3 SPI

`drivers/spi/spi.c` configures SCK/MOSI as AF push-pull and MISO as AF input,
then calls `soc_spi_init()`. The board record selects the peripheral instance
and prescaler.

### 5.3.4 SPI NOR flash (`drivers/nor_flash`)

The directory was renamed from `drivers/flash` to `drivers/nor_flash` because
the implementation is specifically SPI NOR flash. `nor_flash.c` supports
W25Q16/W25Q64-compatible devices:

* JEDEC identification;
* status polling and write enable;
* 256-byte page programming;
* 4 KiB sector erase;
* `flash_api` and a `flash_block_api` view for file systems.

The JEDEC ID, size, sector size, SPI bus name, and chip-select pin are board
data. No chip-specific code is compiled into the driver.

### 5.3.5 I2C and 24C02 EEPROM

`i2c_bitbang.c` implements a portable open-drain bit-banged I2C master.
`eeprom_read()` and `eeprom_write()` in the same file implement 8-byte page
writes and random reads for a 24C02-compatible device. The board record provides
SCL/SDA pins, address, size, and bus delay.

### 5.3.6 SDIO

`drivers/sdio/sdio.c` configures the board-provided SDIO pins and delegates the
SD identification and block protocol to `soc_sdio_init()`,
`soc_sdio_read_blocks()`, and `soc_sdio_write_blocks()`. The block size is
512 bytes.

### 5.3.7 nRF24L01+

`drivers/nrf24/nrf24l01.c` uses a generic SPI device plus board CS/CE/IRQ pins.
It provides register read/write, payload send, and payload receive. The SPI
device is selected by name in the board record.

### 5.3.8 FSMC LCD and touch

`drivers/lcd/lcd_fsmc.c` configures FSMC through `soc_fsmc_init()` and uses the
board-provided command/data addresses. The default panel is an ILI9341-class
controller. `drivers/touch/xpt2046.c` implements a bit-banged XPT2046 reader
using the board touch pins.

### 5.3.9 RTC and USB device controller

`drivers/rtc/rtc.c` wraps `soc_rtc_*`. `drivers/usb_dc/usb_dc.c` wraps the SoC
USB device-controller clock/pin setup and exposes `usb_dc_api`; the protocol
stack adapters use this device by name (`"usb-dc"`).

## 5.4 Adding a portable driver

1. Add an API table to `driver_api.h`.
2. Add a configuration record to `driver_config.h`.
3. Implement the driver using only `soc.h` and the device model.
4. Declare the init function and API symbol in the driver header.
5. Instantiate the device in each board's `board_devices.c`.
6. Gate the driver directory in `drivers/CMakeLists.txt` and add a Kconfig
   symbol.

The driver must not contain board pin numbers, chip-specific register names, or
`_f1`/`_f4` filename suffixes. Register differences belong to `soc/`; pin data
belongs to `boards/`.
