/*
 * ADC driver.
 * SPDX-License-Identifier: MIT
 */
#ifndef __ADC_H__
#define __ADC_H__

#include "device.h"
#include "driver_api.h"
#include "driver_config.h"

extern const struct adc_api adc_api;
int adc_device_init(const struct device *dev);

#endif /* __ADC_H__ */
