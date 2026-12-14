/*
 * Map Cortex-M vectors to the uC/OS-III port handlers.
 * SPDX-License-Identifier: MIT
 */
#include <os.h>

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
