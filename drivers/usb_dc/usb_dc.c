/*
 * Portable USB device-controller low-level driver.
 * SPDX-License-Identifier: MIT
 */
#include "usb_dc.h"
#include "soc.h"

#include "gpio.h"
static int usb_dc_stm32_init(const void *base);
static void usb_dc_stm32_deinit(const void *base);

int usb_dc_device_init(const struct device *dev)
{
	const struct usb_dc_config *cfg = dev->config;
	return usb_dc_stm32_init(cfg->base);
}
static int usb_init_api(const struct device *dev)
{
	return usb_dc_device_init(dev);
}
static void usb_deinit_api(const struct device *dev)
{
	const struct usb_dc_config *cfg = dev->config;
	usb_dc_stm32_deinit(cfg->base);
}
const struct usb_dc_api usb_dc_api = {
	.init = usb_init_api,
	.deinit = usb_deinit_api,
};


/* ---- STM32 register backend ------------------------------------------ */
/*
 * STM32F1/F4 USB device controller low-level clock/GPIO setup.
 * The protocol stack port owns the interrupt vector; this layer only enables
 * the controller and its pins.
 * SPDX-License-Identifier: MIT
 */

#include "soc.h"


static int usb_dc_stm32_init(const void *base)
{
	(void)base;
#if defined(STM32F103xE)
	RCC->APB1ENR |= RCC_APB1ENR_USBEN;
	gpio_stm32_clock_enable(GPIOA);
	gpio_stm32_pin_configure(GPIOA, 11, GPIO_STM32_INPUT, GPIO_STM32_NOPULL, 0);
	gpio_stm32_pin_configure(GPIOA, 12, GPIO_STM32_INPUT, GPIO_STM32_NOPULL, 0);
	NVIC_SetPriority(USB_LP_CAN1_RX0_IRQn, 5);
	NVIC_EnableIRQ(USB_LP_CAN1_RX0_IRQn);
	NVIC_SetPriority(USB_HP_CAN1_TX_IRQn, 5);
	NVIC_EnableIRQ(USB_HP_CAN1_TX_IRQn);
#else
	RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;
	gpio_stm32_clock_enable(GPIOA);
	gpio_stm32_pin_configure(GPIOA, 11, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 10);
	gpio_stm32_pin_configure(GPIOA, 12, GPIO_STM32_AF_PP, GPIO_STM32_NOPULL, 10);
	NVIC_SetPriority(OTG_FS_IRQn, 5);
	NVIC_EnableIRQ(OTG_FS_IRQn);
#endif
	return 0;
}

static void usb_dc_stm32_deinit(const void *base)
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
