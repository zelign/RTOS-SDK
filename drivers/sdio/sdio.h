#ifndef __SDIO_H__
#define __SDIO_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
struct sdio_data {
	uint32_t rca;
	uint32_t block_count;
	uint8_t high_capacity;
};

extern const struct block_api sdio_block_api;
int sdio_device_init(const struct device *dev);
#endif
