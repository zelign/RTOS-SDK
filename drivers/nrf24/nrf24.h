#ifndef __NRF24_H__
#define __NRF24_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct nrf24_api nrf24_api;
int nrf24_device_init(const struct device *dev);
#endif
