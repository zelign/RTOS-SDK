/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Common STM32 SoC interface used by portable drivers.
 */

#ifndef __SOC_H__
#define __SOC_H__

#include <stdint.h>
#include <stddef.h>

#if defined(STM32F103xE)
#include "stm32f1xx.h"
#elif defined(STM32F407xx)
#include "stm32f4xx.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum soc_gpio_mode {
	SOC_GPIO_INPUT = 0,
	SOC_GPIO_OUTPUT_PP,
	SOC_GPIO_OUTPUT_OD,
	SOC_GPIO_AF_PP,
	SOC_GPIO_AF_OD,
	SOC_GPIO_AF_INPUT,
	SOC_GPIO_ANALOG,
};

enum soc_gpio_pull {
	SOC_GPIO_NOPULL = 0,
	SOC_GPIO_PULLUP,
	SOC_GPIO_PULLDOWN,
};

int soc_clock_init(void);
uint32_t soc_clock_hz(void);
void soc_delay_us(uint32_t us);

int soc_gpio_clock_enable(const void *port);
int soc_gpio_config(const void *port, uint8_t pin, enum soc_gpio_mode mode,
		    enum soc_gpio_pull pull, uint8_t af);
void soc_gpio_set(const void *port, uint8_t pin, int value);
int soc_gpio_get(const void *port, uint8_t pin);

int soc_uart_init(const void *base, uint32_t pclk_hz, uint32_t baud);
void soc_uart_putc(const void *base, char c);
int soc_uart_getc(const void *base);

int soc_spi_init(const void *base, uint32_t prescaler);
uint8_t soc_spi_transfer(const void *base, uint8_t tx);

int soc_sdio_init(const void *base);
int soc_sdio_read_blocks(const void *base, uint32_t block, void *buf,
			 uint32_t count);
int soc_sdio_write_blocks(const void *base, uint32_t block, const void *buf,
			  uint32_t count);

int soc_fsmc_init(const void *base, uint32_t bcr, uint32_t btr);

int soc_rtc_init(const void *base);
uint32_t soc_rtc_get(const void *base);
void soc_rtc_set(const void *base, uint32_t value);

int soc_usb_dc_init(const void *base);
void soc_usb_dc_deinit(const void *base);

#ifdef __cplusplus
}
#endif

#endif /* __SOC_H__ */
