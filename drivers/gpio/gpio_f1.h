/*
 * STM32F1 GPIO helpers.
 * SPDX-License-Identifier: MIT
 */

#ifndef __GPIO_F1_H__
#define __GPIO_F1_H__

#include <stm32f1xx.h>

#define GPIO_F1_INPUT 0U
#define GPIO_F1_OUT_10MHZ 1U
#define GPIO_F1_OUT_2MHZ 2U
#define GPIO_F1_OUT_50MHZ 3U

#define GPIO_F1_CNF_ANALOG 0U
#define GPIO_F1_CNF_FLOAT 1U
#define GPIO_F1_CNF_PULL 2U
#define GPIO_F1_CNF_PP 0U
#define GPIO_F1_CNF_OD 1U
#define GPIO_F1_CNF_AF_PP 2U
#define GPIO_F1_CNF_AF_OD 3U

static inline void gpio_f1_clock_enable(GPIO_TypeDef *port)
{
	if (port == GPIOA)
		RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
	else if (port == GPIOB)
		RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
	else if (port == GPIOC)
		RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
	else if (port == GPIOD)
		RCC->APB2ENR |= RCC_APB2ENR_IOPDEN;
	else if (port == GPIOE)
		RCC->APB2ENR |= RCC_APB2ENR_IOPEEN;
	else if (port == GPIOF)
		RCC->APB2ENR |= RCC_APB2ENR_IOPFEN;
	else if (port == GPIOG)
		RCC->APB2ENR |= RCC_APB2ENR_IOPGEN;
	(void)RCC->APB2ENR;
}

#endif
