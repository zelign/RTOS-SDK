/*
 * CherryUSB build configuration for the STM32F103 FS device controller.
 * SPDX-License-Identifier: MIT
 */
#ifndef CHERRYUSB_CONFIG_H
#define CHERRYUSB_CONFIG_H

#include "autoconfig.h"

#define CONFIG_USB_PRINTF(...) do { } while (0)
#define CONFIG_USB_ALIGN_SIZE 4
#define USB_NOCACHE_RAM_SECTION
#define CONFIG_USB_DBG_LEVEL 0
#define CONFIG_USBDEV_ADVANCE_DESC 1
#define CONFIG_USBDEV_MAX_BUS 1
#define CONFIG_USBDEV_EP_NUM 8
#define CONFIG_USBDEV_REQUEST_BUFFER_LEN 512
#define CONFIG_USBDEV_MAX_INTERFACES 4
#define CONFIG_USBDEV_EP0_STACKSIZE 1024
#define CONFIG_USBDEV_EP0_PRIO 4

/* STM32F1 PMA is 16-bit accessible, 512 bytes. */
#define CONFIG_USBDEV_FSDEV_PMA_ACCESS 2
#define CONFIG_USB_FSDEV_RAM_SIZE 512

#endif
