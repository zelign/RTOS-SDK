/*
 * STM32F1 USB FS device controller low-level setup.
 * The protocol stack adapter owns the interrupt vector; this file only
 * enables the peripheral clock and configures PA11/PA12.
 *
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "driver_api.h"
#include "board_cfg.h"
#include "gpio_f1.h"
#include <stm32f1xx.h>

void usb_dc_f1_low_level_init(void)
{
	RCC->APB1ENR |= RCC_APB1ENR_USBEN;
	gpio_f1_clock_enable(BOARD_USB_DM_PORT);
	gpio_f1_clock_enable(BOARD_USB_DP_PORT);
	/* PA11/PA12 floating input, as required by the F1 USB FS PHY. */
	BOARD_USB_DM_PORT->CRH =
		(BOARD_USB_DM_PORT->CRH &
		 ~(0xFU << ((BOARD_USB_DM_PIN & 7U) * 4U))) |
		(0x4U << ((BOARD_USB_DM_PIN & 7U) * 4U));
	BOARD_USB_DP_PORT->CRH =
		(BOARD_USB_DP_PORT->CRH &
		 ~(0xFU << ((BOARD_USB_DP_PIN & 7U) * 4U))) |
		(0x4U << ((BOARD_USB_DP_PIN & 7U) * 4U));
	NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 5);
	NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
	NVIC_SetPriority(USB_HP_CAN1_TX_IRQn, 5);
	NVIC_EnableIRQ(USB_HP_CAN1_TX_IRQn);
}

void usb_dc_f1_low_level_deinit(void)
{
	NVIC_DisableIRQ(USB_LP_CAN1_RX0_IRQn);
	NVIC_DisableIRQ(USB_HP_CAN1_TX_IRQn);
	RCC->APB1ENR &= ~RCC_APB1ENR_USBEN;
}

static int usb_dc_init_dev(const struct device *dev)
{
	(void)dev;
	usb_dc_f1_low_level_init();
	return 0;
}

DEVICE_DEFINE(usb_dc, "z100mini-usb-dc", usb_dc_init_dev, NULL, NULL, NULL,
	      DEVICE_INIT_POST_KERNEL);
