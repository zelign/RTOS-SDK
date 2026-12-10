#ifndef __RTC_H__
#define __RTC_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct rtc_api rtc_api;
int rtc_device_init(const struct device *dev);
#endif
