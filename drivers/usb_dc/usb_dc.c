/*
 * Portable USB device-controller low-level driver.
 * SPDX-License-Identifier: MIT
 */
#include "usb_dc.h"
#include "soc.h"

int usb_dc_device_init(const struct device *dev)
{
	const struct usb_dc_config *cfg = dev->config;
	return soc_usb_dc_init(cfg->base);
}
static int usb_init_api(const struct device *dev)
{
	return usb_dc_device_init(dev);
}
static void usb_deinit_api(const struct device *dev)
{
	const struct usb_dc_config *cfg = dev->config;
	soc_usb_dc_deinit(cfg->base);
}
const struct usb_dc_api usb_dc_api = {
	.init = usb_init_api,
	.deinit = usb_deinit_api,
};
