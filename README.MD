# RTOS_SDK
![Static Badge](https://img.shields.io/badge/version-v0.1.0-red) ![Static Badge](https://img.shields.io/badge/label-rtos_sdk-blue)
<p align="center">
  <img src="https://github.com/zelign/RTOS-SDK/blob/main/docs/logo.png?raw=true" width="500">
</p><br>

The RTOS_SDK provide rapid development components for rtos kernels, like freertos. It supports multiple architectures, such as arm, riscv, 8051, etc, and supports various components, such as fs, cli, and more.
## Features
### Architectures
- ARM
### Drivers
- USART
- SPI
- CLOCK
- FLASH(NOR) + Command
- GPIO
- KEY
- LED
### Supported Boards
- STM32F407ZGT6
### Conponents
- FreeRTOS CLI
- File System
	- FileX
- LibC (Not STD)
### Build System
- Makefile
- Kconfig + memuconfig

## How to get this
### Environment configure
```
#Toolchain install for Ubuntu or others Debian system
sudo apt update
sudo apt install gcc-arm-none-eabi
```
### Build RTOS SDK
```
make arm_stm32_f407zgt6_demo_defconfig
```
The more detailed information please reference to /doc/technical_manual.md

	
