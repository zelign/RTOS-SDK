/*
 * RT-Thread 8051 context-switch hooks.  These are build-compatible stubs;
 * real 8051 context switching is not hardware-validated.
 */
#include <rthw.h>
#include <rtthread.h>
#include <8052.h>

rt_uint8_t *rt_hw_stack_init(void *tentry, void *parameter,
			     rt_uint8_t *stack_addr, void *texit)
{
	(void)tentry; (void)parameter; (void)texit;
	return stack_addr;
}

void rt_hw_context_switch(rt_ubase_t from, rt_ubase_t to)
{
	(void)from; (void)to;
}

void rt_hw_context_switch_to(rt_ubase_t to)
{
	(void)to;
	for (;;)
		;
}

void rt_hw_context_switch_interrupt(rt_ubase_t from, rt_ubase_t to,
				    rt_thread_t from_thread,
				    rt_thread_t to_thread)
{
	(void)from; (void)to; (void)from_thread; (void)to_thread;
}

rt_base_t rt_hw_interrupt_disable(void)
{
	rt_base_t level = EA;
	EA = 0;
	return level;
}

void rt_hw_interrupt_enable(rt_base_t level)
{
	EA = level ? 1 : 0;
}

void rt_hw_interrupt_mask(int vector) { (void)vector; }
void rt_hw_interrupt_umask(int vector) { (void)vector; }
rt_isr_handler_t rt_hw_interrupt_install(int vector, rt_isr_handler_t handler,
					 void *param, const char *name)
{
	(void)vector; (void)handler; (void)param; (void)name;
	return RT_NULL;
}

int rt_hw_cpu_id(void) { return 0; }

int rt_snprintf(char *buf, rt_size_t size, const char *fmt, ...)
{
	(void)fmt;
	if (size)
		buf[0] = '\0';
	return 0;
}

rt_err_t rt_susp_list_enqueue(rt_list_t *susp_list, rt_thread_t thread,
			      int ipc_flags)
{
	(void)susp_list; (void)thread; (void)ipc_flags;
	return RT_EOK;
}
