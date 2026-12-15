/*
 * RT-Thread Nano board port for the SDK.
 * SPDX-License-Identifier: MIT
 */

#include <rthw.h>
#include <rtthread.h>
#include "board_init.h"

extern char _heap_start[];
extern char _heap_end[];

void rt_hw_board_init(void)
{
	rt_system_heap_init((void *)_heap_start,
			    (void *)(_heap_start + CONFIG_RTTHREAD_HEAP_SIZE));
}

void rt_hw_systick_init(void)
{
	NVIC_SetPriority(SysTick_IRQn, (1U << __NVIC_PRIO_BITS) - 1U);
	SysTick->LOAD = (SystemCoreClock / RT_TICK_PER_SECOND) - 1u;
	SysTick->VAL = 0u;
	SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
			SysTick_CTRL_TICKINT_Msk |
			SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Handler(void)
{
	rt_interrupt_enter();
	rt_tick_increase();
	rt_interrupt_leave();
}

void rt_hw_console_output(const char *str)
{
	(void)str;
}

void rt_hw_cpu_shutdown(void)
{
	for (;;)
		;
}
