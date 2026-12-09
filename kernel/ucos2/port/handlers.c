/*
 * Map the Cortex-M exception vectors to the uC/OS-II port handlers.
 * SPDX-License-Identifier: MIT
 */

#include "ucos_ii.h"

void OS_CPU_SysTickHandler(void);
void OS_CPU_PendSVHandler(void);

void SysTick_Handler(void)
{
	OS_CPU_SysTickHandler();
}

void PendSV_Handler(void)
{
	OS_CPU_PendSVHandler();
}
