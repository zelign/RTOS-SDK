/*
 * Window watchdog driver.
 * SPDX-License-Identifier: MIT
 */
#ifndef __WWDG_H__
#define __WWDG_H__

#include "device.h"
#include "driver_api.h"
#include "driver_config.h"

extern const struct wwdg_api wwdg_api;
int wwdg_device_init(const struct device *dev);

#endif /* __WWDG_H__ */
