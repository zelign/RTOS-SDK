/*
 * STM32 CMSIS/register contract shared by the driver backends.
 * Driver interfaces are declared in the corresponding driver headers.
 */
#ifndef __SOC_H__
#define __SOC_H__

#include <stdint.h>
#include <stddef.h>

#if defined(STM32F103xE)
#include "stm32f1xx.h"
#elif defined(STM32F407xx)
#include "stm32f4xx.h"
#endif

#endif /* __SOC_H__ */
