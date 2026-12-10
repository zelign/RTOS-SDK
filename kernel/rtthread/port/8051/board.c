/*
 * RT-Thread 8051 board port.  Build-oriented: Timer0 tick and a small
 * XDATA kernel heap are provided; hardware scheduling is not validated.
 */
#include <rthw.h>
#include <rtthread.h>
#include <8052.h>
#include "board.h"

#define RT_8051_HEAP_SIZE 1024
static __xdata rt_uint8_t rt_heap[RT_8051_HEAP_SIZE];

void rt_hw_board_init(void)
{
	rt_system_heap_init(rt_heap, rt_heap + sizeof(rt_heap));

	/* Timer 0, mode 1, 100 Hz from 11.0592 MHz / 12. */
	TMOD = (TMOD & 0xF0) | 0x01;
	TH0 = 0xDC;
	TL0 = 0x00;
	ET0 = 1;
	EA = 1;
	TR0 = 1;
}

void timer0_isr(void) __interrupt(1)
{
	TH0 = 0xDC;
	TL0 = 0x00;
	rt_interrupt_enter();
	rt_tick_increase();
	rt_interrupt_leave();
}

void rt_hw_systick_init(void)
{
}

void rt_hw_console_output(const char *str) { (void)str; }
void rt_hw_cpu_reset(void) { for (;;) ; }
void rt_hw_cpu_shutdown(void) { for (;;) ; }
const char *rt_hw_cpu_arch(void) { return "8051"; }
