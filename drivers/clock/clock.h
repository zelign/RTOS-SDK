/*
 * STM32 clock and busy-wait driver backend.
 * SPDX-License-Identifier: MIT
 */
#ifndef __CLOCK_H__
#define __CLOCK_H__

#include <stdint.h>

int clock_stm32_init(void);
uint32_t clock_stm32_get_hz(void);
/* Hardware timing delay; independent of RTOS state. */
void clock_delay_us(uint32_t usec);

#endif /* __CLOCK_H__ */
