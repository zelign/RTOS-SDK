/*
 * TinyUSB configuration for the STM32F103 FS device controller.
 * SPDX-License-Identifier: MIT
 */
#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#include "autoconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CFG_TUSB_MCU OPT_MCU_STM32F1
#define CFG_TUSB_OS OPT_OS_NONE
#define CFG_TUSB_DEBUG 0

#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)
#define CFG_TUSB_RHPORT1_MODE OPT_MODE_NONE

#define CFG_TUD_ENABLED 1
#define CFG_TUH_ENABLED 0

#define CFG_TUD_ENDPOINT0_SIZE 64

#define CFG_TUD_CDC 1
#define CFG_TUD_CDC_RX_BUFSIZE 256
#define CFG_TUD_CDC_TX_BUFSIZE 256
#define CFG_TUD_CDC_EP_BUFSIZE 64

#define BOARD_TUD_RHPORT 0
#define BOARD_TUD_MAX_SPEED OPT_MODE_FULL_SPEED

#ifdef __cplusplus
}
#endif

#endif
