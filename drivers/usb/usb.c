#include "usbd_conf_template.h.h"

#include "usbd_core.h"
#include "usbd_cdc.h"

USBD_HandleTypeDef cUSBDevice;

static uint32_t usb_cdc_init(void) {
	/* Init Device Library */
	USBD_Init(&cUSBDevice, &Class_Desc, 0);

	/* Add Supported Class */
	USBD_RegisterClass(&cUSBDevice, Class_Desc);

	/* Start Device Process */
	USBD_Start(&cUSBDevice);

	return 0;
}

void usb_init(void) {
	usb_cdc_init();
}

#ifdef CONFIG_USART
BOOT_INIT_2(usb_init);
#endif