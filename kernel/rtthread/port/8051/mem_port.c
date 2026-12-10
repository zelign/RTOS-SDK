/*
 * Minimal RT-Thread memory and timer stubs for the 8051 build-only port.
 */
#include <rtthread.h>
#include <rthw.h>

static rt_uint8_t *heap_ptr;
static rt_uint8_t *heap_end;

void rt_system_heap_init(void *begin_addr, void *end_addr)
{
	heap_ptr = (rt_uint8_t *)begin_addr;
	heap_end = (rt_uint8_t *)end_addr;
}
void rt_system_heap_init_generic(void *begin_addr, void *end_addr)
{
	rt_system_heap_init(begin_addr, end_addr);
}

void *rt_malloc(rt_size_t size)
{
	size = (size + 3u) & ~3u;
	if (!heap_ptr || heap_ptr + size > heap_end)
		return RT_NULL;
	void *p = heap_ptr;
	heap_ptr += size;
	return p;
}

void rt_free(void *ptr) { (void)ptr; }

void *rt_realloc(void *ptr, rt_size_t newsize)
{
	(void)ptr;
	return rt_malloc(newsize);
}

void *rt_calloc(rt_size_t count, rt_size_t size)
{
	rt_size_t total = count * size;
	void *p = rt_malloc(total);
	if (p) {
		rt_memset(p, 0, total);
	}
	return p;
}

int __rt_ffs(int value)
{
	int bit = 1;
	if (value == 0)
		return 0;
	while (!(value & 1)) {
		value >>= 1;
		bit++;
	}
	return bit;
}

void rt_system_timer_init(void) {}
void rt_timer_check(void) {}
void rt_thread_defunct_enqueue(rt_thread_t thread) { (void)thread; }
void rt_defunct_execute(void) {}

void rt_timer_init(rt_timer_t timer, const char *name,
		   void (*timeout)(void *), void *parameter,
		   rt_tick_t time, rt_uint8_t flag)
{
	(void)timer; (void)name; (void)timeout; (void)parameter;
	(void)time; (void)flag;
}
rt_err_t rt_timer_detach(rt_timer_t timer) { (void)timer; return RT_EOK; }
rt_err_t rt_timer_start(rt_timer_t timer) { (void)timer; return RT_EOK; }
rt_err_t rt_timer_stop(rt_timer_t timer) { (void)timer; return RT_EOK; }
rt_err_t rt_timer_control(rt_timer_t timer, int cmd, void *arg)
{
	(void)timer; (void)cmd; (void)arg;
	return RT_EOK;
}

void rt_mutex_drop_thread(rt_mutex_t mutex, rt_thread_t thread)
{
	(void)mutex; (void)thread;
}
rt_err_t rt_mutex_release(rt_mutex_t mutex)
{
	(void)mutex;
	return RT_EOK;
}
