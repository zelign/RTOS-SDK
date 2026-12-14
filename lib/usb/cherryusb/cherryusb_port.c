/*
 * CherryUSB CDC-ACM adapter for the Z100 Mini (STM32F1 USB FS device).
 * SPDX-License-Identifier: MIT
 */

#include "usb_device.h"
#include "usbd_core.h"
#include "usbd_cdc_acm.h"
#include "usb_cdc.h"
#include "device.h"
#include "soc.h"
#include "driver_api.h"
#include "usb_dc.h"

static const struct usb_dc_api *usb_dc(void)
{
	const struct device *dev = device_get_binding("usb-dc");
	return dev ? (const struct usb_dc_api *)dev->api : NULL;
}

#define CDC_IN_EP 0x81
#define CDC_OUT_EP 0x02
#define CDC_INT_EP 0x83

#define USBD_VID CONFIG_USB_VID
#define USBD_PID CONFIG_USB_PID
#define USBD_MAX_POWER 100

#if defined(STM32F103xE)
#define USB_DC_BASE ((uintptr_t)USB)
#else
#define USB_DC_BASE ((uintptr_t)USB_OTG_FS)
#endif

#define USB_CONFIG_SIZE (9 + CDC_ACM_DESCRIPTOR_LEN)

static const uint8_t device_descriptor[] = {
	USB_DEVICE_DESCRIPTOR_INIT(USB_2_0, 0xEF, 0x02, 0x01, USBD_VID,
				   USBD_PID, 0x0100, 0x01)
};

static const uint8_t config_descriptor_fs[] = {
	USB_CONFIG_DESCRIPTOR_INIT(USB_CONFIG_SIZE, 0x02, 0x01,
				   USB_CONFIG_BUS_POWERED, USBD_MAX_POWER),
	CDC_ACM_DESCRIPTOR_INIT(0x00, CDC_INT_EP, CDC_OUT_EP, CDC_IN_EP,
				USB_BULK_EP_MPS_FS, 0x02)
};

static const char *string_descriptors[] = {
	(const char[]){ 0x09, 0x04 },
	CONFIG_USB_STRING_MANUFACTURER,
	CONFIG_USB_STRING_PRODUCT,
	"0001",
};

static const uint8_t *device_descriptor_callback(uint8_t speed)
{
	(void)speed;
	return device_descriptor;
}

static const uint8_t *config_descriptor_callback(uint8_t speed)
{
	(void)speed;
	return config_descriptor_fs;
}

static const char *string_descriptor_callback(uint8_t speed, uint8_t index)
{
	(void)speed;
	if (index >= sizeof(string_descriptors) / sizeof(char *))
		return NULL;
	return string_descriptors[index];
}

static const struct usb_descriptor cdc_descriptor = {
	.device_descriptor_callback = device_descriptor_callback,
	.config_descriptor_callback = config_descriptor_callback,
	.string_descriptor_callback = string_descriptor_callback,
};

static void usbd_event_handler(uint8_t busid, uint8_t event)
{
	(void)busid;
	(void)event;
}

void usbd_cdc_acm_bulk_out(uint8_t busid, uint8_t ep, uint32_t nbytes)
{
	(void)busid;
	(void)ep;
	(void)nbytes;
}

void usbd_cdc_acm_bulk_in(uint8_t busid, uint8_t ep, uint32_t nbytes)
{
	(void)busid;
	(void)ep;
	(void)nbytes;
}

static struct usbd_endpoint cdc_out_ep = {
	.ep_addr = CDC_OUT_EP,
	.ep_cb = usbd_cdc_acm_bulk_out,
};

static struct usbd_endpoint cdc_in_ep = {
	.ep_addr = CDC_IN_EP,
	.ep_cb = usbd_cdc_acm_bulk_in,
};

static struct usbd_interface intf0;
static struct usbd_interface intf1;

void usb_dc_low_level_init(uint8_t busid)
{
	(void)busid;
	const struct usb_dc_api *api = usb_dc();
	if (api && api->init) {
		const struct device *dev = device_get_binding("usb-dc");
		api->init(dev);
	}
}

void usb_dc_low_level_deinit(uint8_t busid)
{
	(void)busid;
	const struct usb_dc_api *api = usb_dc();
	if (api && api->deinit) {
		const struct device *dev = device_get_binding("usb-dc");
		api->deinit(dev);
	}
}

void USB_LP_CAN1_RX0_IRQHandler(void)
{
	USBD_IRQHandler(0);
}

void USB_HP_CAN1_TX_IRQHandler(void)
{
	USBD_IRQHandler(0);
}

int usb_device_init(void)
{
	const struct usb_dc_api *api = usb_dc();
	if (api && api->init) {
		const struct device *dev = device_get_binding("usb-dc");
		api->init(dev);
	}
	usbd_desc_register(0, &cdc_descriptor);
	usbd_add_interface(0, usbd_cdc_acm_init_intf(0, &intf0));
	usbd_add_interface(0, usbd_cdc_acm_init_intf(0, &intf1));
	usbd_add_endpoint(0, &cdc_out_ep);
	usbd_add_endpoint(0, &cdc_in_ep);
	return usbd_initialize(0, USB_DC_BASE, usbd_event_handler);
}
