/*
 * STM32F1 SPI2 bus helpers.
 * SPDX-License-Identifier: MIT
 */
#ifndef __SPI_F1_H__
#define __SPI_F1_H__

#include <stdint.h>

int spi2_bus_init(void);
uint8_t spi2_bus_transfer(uint8_t tx);

#endif
