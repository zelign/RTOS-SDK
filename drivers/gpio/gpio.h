#ifndef __GPIO_H__
#define __GPIO_H__
#include "device.h"
#include "driver_api.h"
extern const struct gpio_api gpio_api;
int gpio_device_init(const struct device *dev);
#endif
