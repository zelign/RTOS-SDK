# RTOS-SDK Technical Manual

**A Configurable Multi-Kernel Embedded Software Development Kit for ARM Cortex-M and 8051 Platforms**

Version 0.3 — December 2026

## Abstract

RTOS-SDK is a board- and kernel-neutral embedded software framework. It combines
a Kconfig/CMake build system, a west-based command interface, a portable device
model, a SoC abstraction layer, four RTOS kernels, a POSIX-compatible compatibility
layer, USB protocol stacks, file systems, and a persistent key-value store. The
framework currently supports the STM32F103ZET6 Z100 Mini, the STM32F407ZGT6
T100, and the STC89C51/STC89C52 8051 boards. The design isolates board pin data and SoC
register data from portable driver implementations; the same UART, SPI, GPIO,
flash, EEPROM, SDIO, nRF24L01, LCD, touch, RTC, and USB device-controller code
is reused across boards.

This manual documents the complete public interface, the runtime and build
workflows, the driver and kernel extension points, and the validation matrix.
It is generated as an HTML Help (CHM) document for offline use.

## Document conventions

* `CONFIG_*` denotes a Kconfig symbol.
* `struct device` is the runtime device instance created by `DEVICE_DEFINE()`.
* Paths are relative to the repository root unless stated otherwise.
* Figures are numbered; tables are numbered by section.
* Code fragments are compilable against the headers described in
  Chapter 10.

## Reading guide

| Chapter | Audience | Content |
| --- | --- | --- |
| 1 | All | Scope and design goals |
| 2 | Architects | Layer model and key flows |
| 3 | Build engineers | west, Kconfig, CMake, output layout |
| 4 | Board bring-up | SoC abstraction and pin maps |
| 5 | Driver developers | Device model, APIs, driver catalogue |
| 6 | Kernel integrators | FreeRTOS/uC/OS/RT-Thread and POSIX |
| 7 | Middleware users | USB, file systems, settings, FlashDB |
| 8 | Validation | stlink, mkimg, build matrix |
| 9 | Porting | Add a board, SoC, driver, or kernel |
| 10 | API users | Function reference |

![Layered architecture](figures/architecture.png)

**Figure 1.** Layered RTOS-SDK architecture. Board data, SoC backends, portable
drivers, middleware and the kernel-neutral POSIX layer are separated by stable
interfaces.
