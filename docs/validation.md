# Validation

## Environment

* Host: Linux
* Compiler: arm-none-eabi-gcc 13.2.1
* CMake 3.28.3, Ninja 1.11.1
* Third-party revisions verified with `python3 scripts/fetch_third_party.py --check`

## Scope

The environment has no Z100 Mini board and no QEMU machine model for the
STM32F103, so this run is **build/link validation**. Every configuration below
was configured through Kconfig, compiled, linked, and converted to ELF/HEX/BIN.

Runtime-only behaviour (actual LED/UART/SD/USB/FS I/O) still requires a board.
The source for each configuration is in `boards/configs/`; logs are in
`output/validation/`.

## Commands

```sh
make fetch
python3 scripts/validate_matrix.py
```

A single configuration:

```sh
make arm_stm32_f103z100mini_drivers_z100mini_defconfig
# or
west config --config arm_stm32_f103z100mini_drivers_z100mini_defconfig
```

## Results (23/23 PASS)

| Group | Configuration |
| --- | --- |
| kernel | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread Nano |
| drivers | GPIO/LED/KEY, USART, SPI+W25Q64, I2C+24C02, SDIO, nRF24L01, FSMC LCD, XPT2046, RTC, USB DC, all drivers |
| USB | CherryUSB CDC, TinyUSB CDC |
| filesystem | littlefs, FatFs, FileX |
| settings | FlashDB + settings |
| libc | nanoprintf |
| legacy | STM32F407ZGT6 demo |

The machine-readable table, memory usage and artifact sizes are regenerated at
`output/validation/summary.md`.

## Memory note

The F103 linker script fills the remaining SRAM with the SDK heap, so
`--print-memory-usage` reports RAM as 100% by design. Flash usage per
configuration is in the summary table.
