/*
 * Clock facade; the actual PLL setup lives in the SoC layer.
 * SPDX-License-Identifier: MIT
 */
#include "device.h"
#include "soc.h"

uint32_t clock_get_hz(void) { return soc_clock_hz(); }
static int clock_dev_init(const struct device *dev) { (void)dev; return 0; }
DEVICE_DEFINE(clock, "clock", clock_dev_init, NULL, NULL, NULL,
	      DEVICE_INIT_EARLY);
