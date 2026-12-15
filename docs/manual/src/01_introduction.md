# 1. Introduction

## 1.1 Motivation

Embedded SDKs frequently duplicate driver code for every board and every RTOS.
A UART driver written for an STM32F1 device is often copied and renamed for an
STM32F4 board, while the only real differences are the GPIO alternate-function
number, the peripheral base address, and the APB clock. This duplication makes
maintenance, validation, and porting expensive.

RTOS-SDK addresses the problem with three separations:

1. **Board data vs. driver logic.** Pin numbers, port instances, chip-select
   lines, and alternate-function numbers live in `boards/`.
2. **SoC register access vs. peripheral logic.** Clock, GPIO, UART, SPI, SDIO,
   FSMC, RTC, and USB register programming live behind `soc/include/soc.h`.
3. **Application API vs. kernel implementation.** Threads, mutexes,
   semaphores, message queues, and time services are exposed through a single
   POSIX-compatible API and implemented by one selected kernel port.

## 1.2 Design goals

* Preserve a configuration-first workflow: no compilation without a selected
  configuration.
* Make every driver reusable across boards and SoCs.
* Support FreeRTOS, uC/OS-II, uC/OS-III, and RT-Thread Nano with one application
  source.
* Keep third-party code unmodified and isolated in `lib/` and `kernel/`.
* Provide reproducible, loggable build validation for every supported
  configuration.
* Provide an offline, detailed technical manual.

## 1.3 Repository layout

| Path | Purpose |
| --- | --- |
| `arch/` | Architecture startup, vector table, initcall framework |
| `soc/` | CMSIS device headers and STM32 SoC abstraction |
| `boards/` | Board pin data, device instances, linker scripts |
| `drivers/` | Portable device model and driver implementations |
| `kernel/` | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread Nano |
| `lib/` | POSIX layer, USB, file systems, FlashDB, settings, libc |
| `products/` | Application entry points |
| `scripts/` | sdk_build, west wrapper, defconfig selector, validation |
| `tools/` | stlink host tools and mkimg |
| `docs/` | Technical manual sources and generated CHM |
| `west.yml` | Upstream provenance and branch revisions |

## 1.4 Supported targets

| Architecture | Board | SoC | Kernel options |
| --- | --- | --- | --- |
| ARM Cortex-M3 | PuZhong F103 Z100 Mini | STM32F103ZET6 | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread, bare metal |
| ARM Cortex-M4 | PuZhong F407 Dingtong T100 | STM32F407ZGT6 | FreeRTOS, uC/OS-II, uC/OS-III, RT-Thread, bare metal |
| 8051 | STC89C51/STC89C52 carrier | STC89C51, STC89C52 | bare metal, plus build-validated FreeRTOS/uC-OS/RT-Thread ports |

## 1.5 Contributions

The framework provides a single `struct device` contract, a board-owned
configuration record for every driver, a SoC-level hardware abstraction, a
kernel-neutral POSIX API, a single-level defconfig `west config` selector, a
west-driven build/flash workflow, and a 16-entry build validation matrix.
