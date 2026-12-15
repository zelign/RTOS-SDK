/*
 * TinyUSB CDC-ACM adapter for the Z100 Mini (STM32F1 USB FS device).
 * SPDX-License-Identifier: MIT
 */

#include "usb_device.h"
#include "tusb.h"
#include <string.h>
#include <stm32f1xx.h>
#include "device.h"
#include "driver_api.h"
#include "usb_dc.h"

enum {
	ITF_NUM_CDC = 0,
	ITF_NUM_CDC_DATA,
	ITF_NUM_TOTAL
};

#define EPNUM_CDC_NOTIF 0x81
#define EPNUM_CDC_OUT 0x02
#define EPNUM_CDC_IN 0x82

#define CONFIG_TOTAL_LEN (9 + TUD_CDC_DESC_LEN)

static const tusb_desc_device_t desc_device = {
	.bLength = sizeof(tusb_desc_device_t),
	.bDescriptorType = TUSB_DESC_DEVICE,
	.bcdUSB = 0x0200,
	.bDeviceClass = TUSB_CLASS_MISC,
	.bDeviceSubClass = MISC_SUBCLASS_COMMON,
	.bDeviceProtocol = MISC_PROTOCOL_IAD,
	.bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
	.idVendor = CONFIG_USB_VID,
	.idProduct = CONFIG_USB_PID,
	.bcdDevice = 0x0100,
	.iManufacturer = 0x01,
	.iProduct = 0x02,
	.iSerialNumber = 0x03,
	.bNumConfigurations = 0x01,
};

static const uint8_t desc_configuration[] = {
	TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN,
			      TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP, 100),
	TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 4, EPNUM_CDC_NOTIF, 8,
			   EPNUM_CDC_OUT, EPNUM_CDC_IN, 64),
};

static const char *string_desc_arr[] = {
	(const char[]){ 0x09, 0x04 },
	CONFIG_USB_STRING_MANUFACTURER,
	CONFIG_USB_STRING_PRODUCT,
	"0001",
};

uint8_t const *tud_descriptor_device_cb(void)
{
	return (uint8_t const *)&desc_device;
}

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
	(void)index;
	return desc_configuration;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
	(void)langid;
	static uint16_t desc_str[32];
	uint8_t chr_count;

	if (index == 0) {
		desc_str[1] = 0x0409;
		chr_count = 1;
	} else {
		if (index >= sizeof(string_desc_arr) / sizeof(string_desc_arr[0]))
			return NULL;
		const char *str = string_desc_arr[index];
		chr_count = (uint8_t)strlen(str);
		if (chr_count > 31)
			chr_count = 31;
		for (uint8_t i = 0; i < chr_count; i++)
			desc_str[1 + i] = str[i];
	}
	desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * chr_count + 2));
	return desc_str;
}

void USB_LP_CAN1_RX0_IRQHandler(void)
{
	dcd_int_handler(0);
}

void USB_HP_CAN1_TX_IRQHandler(void)
{
	dcd_int_handler(0);
}

int usb_device_init(void)
{
	const struct device *dev = device_get_binding("usb-dc");
	const struct usb_dc_api *api = dev ? (const struct usb_dc_api *)dev->api : NULL;
	if (api && api->init)
		api->init(dev);
	return tusb_init() ? 0 : -1;
}
