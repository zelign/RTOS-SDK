# RTOS-SDK

**A configurable multi-kernel embedded SDK for STM32F1, STM32F4 and 8051.**

RTOS-SDK combines a Kconfig/CMake build system, a single-level west
defconfig workflow, a portable device model, a SoC abstraction layer, four RTOS kernels,
a POSIX-compatible compatibility layer, USB stacks, file systems, and a persistent
settings store.

## Features

* **Boards**: PuZhong F103 Z100 Mini (STM32F103ZET6), PuZhong F407 Dingtong T100
  (STM32F407ZGT6), STC89C51/STC89C52 (8051).
* **Kernels**: FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread Nano, bare metal.
  The 8051 targets build the same four kernels; see the validation caveat below.
* **POSIX layer**: standard `pthread`, `sem`, `mq` and `clock` APIs, with
  a small set of SDK kernel-lifecycle extensions.
* **Drivers**: GPIO, LED, key, USART, SPI, I2C/24C02, SPI NOR flash (W25Q16/
  W25Q64), SDIO, nRF24L01+, FSMC LCD, XPT2046 touch, RTC, WWDG, ADC, USB
  device controller.  Every driver is a Zephyr-style `DEVICE_DEFINE()`
  instance with an independent init result.
* **USB stacks**: CherryUSB CDC, TinyUSB CDC.
* **File systems**: littlefs, FatFs, Eclipse FileX.
* **Storage**: FlashDB + settings + FAL RAM backend.
* **CLI** — [STM32 commands](docs/cli.md) include `kernel`, `device`, `spi`, `i2c`,
  `sf`, `led`, `gpio`, `adc` and `rtc`.
* **Tooling**: stlink build/flash, STC-ISP download guidance, FAT image creation
  (`tools/mkimg`), a 16-entry build validation matrix, and an on-target
  `app_selftest()` report for drivers, POSIX and storage components.

> 8051 kernel builds are build/link validated with relaxed code/XRAM sizes.
> The generated images exceed the 4 KiB/8 KiB code flash of the STC89C51/52
> parts; running them requires a larger 8051 variant or a reduced port.

## Environment

```sh
./scripts/setup_west_venv.py
source /opt/rtos-sdk-venv/bin/activate
```

The installer reads `cmake/tools.yml` and creates an isolated venv under
`/opt/rtos-sdk-venv`. It never modifies the system Python or `~/.local`.

System packages needed for ARM, 8051, stlink and images:

```sh
sudo apt install gcc-arm-none-eabi sdcc libusb-1.0-0-dev \
                 dosfstools mtools python3-venv psmisc
```

## Workflow

```sh
west config      # single-level defconfig selector; saved to .west/config
west menuconfig  # Kconfig menu editor (same role as make menuconfig)
west build       # build the saved configuration
west validate    # build every supported configuration
west flash       # ARM: st-flash; 8051: prints STC-ISP instructions
west flash --console  # F407 T100: flash and stay at the serial prompt
west console     # reset and open the CLI on /dev/ttyUSB0
west reset       # restart for a terminal already open on the UART
west stlink      # build tools/stlink
west clean       # remove output/ and the saved configuration
west setup       # refresh the /opt venv
```

For F407 T100 use `west flash --console` to see the boot log and enter
`help` or `sf id`. Press Ctrl+] to exit. When picocom or minicom is
already running at 115200 8N1 with flow control off, use `west flash` in
another shell. Logs and commands stay in the existing terminal. See
[Serial console](docs/build_and_config.md#f407-t100-serial-console).

`west config`, `west menuconfig` and `west build` intentionally take no
options. The single-level list is the configuration interface; the selected
`*_defconfig` and its arch, board, kernel, product and soc are saved in
`.west/config` for `west build`.  `west menuconfig` opens the top-level
`Kconfig` with kconfiglib, seeds it from the selected defconfig, and saves a
complete `.west/menuconfig.config` that `west build` uses directly.

Build output:

```
output/{arch}-{board}-{kernel}-{soc}/
```

Examples:

```
output/arm-f103z100mini-freertos-stm32f1/z100mini.hex
output/arm-f407t100-freertos-stm32f4/z100mini.hex
output/8051-stc89c51-none-stc89c51/firmware.hex
output/8051-stc89c52-freertos-stc89c52/firmware.hex
```

## Directory layout

| Path | Content |
| --- | --- |
| `arch/` | startup, vectors, initcalls |
| `soc/` | CMSIS headers and `soc.h` contract; register functions live in the corresponding `drivers/*/*.c` files |
| `boards/` | board pin data, device instances, linker scripts |
| `drivers/` | portable device model and drivers |
| `kernel/` | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread |
| `lib/` | POSIX, USB, filesystems, FlashDB, settings, libc |
| `products/` | application entry points |
| `scripts/` | build, west, setup, validation |
| `tools/` | stlink and mkimg |
| `docs/` | technical manual, sources and `RTOS-SDK.chm` |

## Documentation

The complete English manual is in `docs/RTOS-SDK.chm`. Its sources are under
`docs/manual/src/`; rebuild with:

```sh
python3 docs/manual/build_docs.py
```

The CHM covers architecture, build workflow, board/SoC pin maps, every driver
API, kernel/POSIX contracts, USB/filesystem/settings usage, tools, validation,
porting, and a complete API reference.
