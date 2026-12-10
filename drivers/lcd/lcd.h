#ifndef __LCD_H__
#define __LCD_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct display_api display_api;
int lcd_device_init(const struct device *dev);
#endif
