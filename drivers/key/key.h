#ifndef __KEY_H__
#define __KEY_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct key_api key_api;
int key_device_init(const struct device *dev);
#endif
