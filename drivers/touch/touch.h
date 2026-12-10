#ifndef __TOUCH_H__
#define __TOUCH_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct touch_api touch_api;
int touch_device_init(const struct device *dev);
#endif
