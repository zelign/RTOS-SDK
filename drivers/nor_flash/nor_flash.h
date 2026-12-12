#ifndef __NOR_FLASH_H__
#define __NOR_FLASH_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct flash_api flash_api;
extern const struct block_api flash_block_api;
int flash_device_init(const struct device *dev);
#endif
