#ifndef __I2C_H__
#define __I2C_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct i2c_api i2c_api;
int i2c_device_init(const struct device *dev);
int eeprom_device_init(const struct device *dev);
int eeprom_read(const struct device *dev, uint16_t offset, void *buf, size_t len);
int eeprom_write(const struct device *dev, uint16_t offset, const void *buf, size_t len);
#endif
