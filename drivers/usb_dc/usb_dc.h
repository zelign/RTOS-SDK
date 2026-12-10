#ifndef __USB_DC_H__
#define __USB_DC_H__
#include "device.h"
#include "driver_api.h"
#include "driver_config.h"
extern const struct usb_dc_api usb_dc_api;
int usb_dc_device_init(const struct device *dev);
#endif
