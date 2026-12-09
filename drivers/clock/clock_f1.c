/*
 * STM32F1 clock facade.
 * The actual 72 MHz PLL setup runs from boards/.../board.c as a boot initcall.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include <stm32f1xx.h>

uint32_t clock_get_hz(void)
{
	return SystemCoreClock;
}

static int clock_dev_init(const struct device *dev)
{
	(void)dev;
	return SystemCoreClock ? 0 : -1;
}

DEVICE_DEFINE(clock, "z100mini-clock", clock_dev_init, NULL, NULL, NULL,
	      DEVICE_INIT_EARLY);
