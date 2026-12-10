#ifndef __SDIO_H__
#define __SDIO_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern struct block_api sdio_block_api;
int sdio_device_init(const struct device *dev);
#endif
