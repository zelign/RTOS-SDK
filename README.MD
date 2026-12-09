# RTOS_SDK
![version](https://img.shields.io/badge/version-v0.2.0-red) ![label](https://img.shields.io/badge/label-rtos_sdk-blue)
<p align="center">
  <img src="https://github.com/zelign/RTOS-SDK/blob/main/docs/logo.png?raw=true" width="500">
</p><br>

RTOS_SDK provides reusable kernels, drivers, POSIX compatibility and libraries
for embedded projects. It keeps the original defconfig-first workflow and adds
a west-compatible front end, a Kconfig-driven CMake build and a device model.

## Features

### Architectures
- ARM Cortex-M3 (STM32F103ZET6)
- ARM Cortex-M4 (STM32F407ZGT6)

### Kernels
- FreeRTOS
- Micrium uC/OS-II
- Micrium uC/OS-III
- RT-Thread Nano
- Unified POSIX-style layer (`lib/posix`): threads, mutexes, semaphores,
  message queues, clock/delay

### Boards
- 普中 F103 Z100 Mini (STM32F103ZET6, 8 MHz HSE, 512K flash / 64K SRAM)
- STM32F407ZGT6 demo

### Drivers (Z100 Mini)
- GPIO, LED, KEY
- USART1 (CH340C)
- SPI2 + W25Q64
- I2C1 + 24C02 EEPROM
- SDIO / TF card
- nRF24L01+
- FSMC LCD (ILI9341-class) + XPT2046 touch
- Native USB FS device controller
- RTC (LSE)

### Libraries
- USB: CherryUSB CDC, TinyUSB CDC
- File systems: littlefs, FatFs, Eclipse FileX
- Settings + FlashDB (FAL port)
- FreeRTOS+CLI, SDK libc, nanoprintf

## How to get this

### Environment
```sh
sudo apt update
sudo apt install gcc-arm-none-eabi cmake ninja-build python3
python3 -m pip install --user kconfiglib
```

### Fetch pinned third-party sources
```sh
make fetch          # or: west update
```

### Build
A defconfig is still required before compiling:
```sh
make configs
make arm_stm32_f103z100mini_drivers_z100mini_defconfig
```

Interactive single-level configuration selector:
```sh
export PATH="$PWD/scripts:$PATH"
west config
```

The wrapper keeps upstream `west config` settings syntax working; see
`docs/build_and_config.md` for the exact compatibility rule.

### Validation
```sh
make validate
cat output/validation/summary.md
```

Detailed documentation:

* `docs/build_and_config.md` — build system, west wrapper, Kconfig/CMake
* `docs/peripherals.md` — schematic peripheral inventory and pin map
* `docs/validation.md` — validation scope and results
