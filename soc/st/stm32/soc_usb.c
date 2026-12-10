/*
 * STM32F1/F4 USB device controller low-level clock/GPIO setup.
 * The protocol stack port owns the interrupt vector; this layer only enables
 * the controller and its pins.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"

int soc_usb_dc_init(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	RCC->APB1ENR |= RCC_APB1ENR_USBEN;
	soc_gpio_clock_enable(GPIOA);
	soc_gpio_config(GPIOA, 11, SOC_GPIO_INPUT, SOC_GPIO_NOPULL, 0);
	soc_gpio_config(GPIOA, 12, SOC_GPIO_INPUT, SOC_GPIO_NOPULL, 0);
	NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 5);
	NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
	NVIC_SetPriority(USB_HP_CAN1_TX_IRQn, 5);
	NVIC_EnableIRQ(USB_HP_CAN1_TX_IRQn);
#else
	RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
	soc_gpio_clock_enable(GPIOA);
	soc_gpio_config(GPIOA, 11, SOC_GPIO_AF_PP, SOC_GPIO_NOPULL, 10);
	soc_gpio_config(GPIOA, 12, SOC_GPIO_AF_PP, SOC_GPIO_NOPULL, 10);
	NVIC_SetPriority(OTG_FS_IRQn, 5);
	NVIC_EnableIRQ(OTG_FS_IRQn);
#endif
	return 0;
}

void soc_usb_dc_deinit(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	NVIC_DisableIRQ(USB_LP_CAN1_RX0_IRQn);
	NVIC_DisableIRQ(USB_HP_CAN1_TX_IRQn);
	RCC->APB1ENR &= ~RCC_APB1ENR_USBEN;
#else
	NVIC_DisableIRQ(OTG_FS_IRQn);
	RCC->AHB2ENR &= ~RCC_AHB2ENR_OTGFSEN;
#endif
}
