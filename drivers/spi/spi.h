#ifndef __SPI_H__
#define __SPI_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct spi_api spi_api;
int spi_device_init(const struct device *dev);
#endif
