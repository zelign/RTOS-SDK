/*
 * Minimal POSIX thread/time port for RT-Thread Nano on SDCC/8051.
 *
 * Kernel interaction is confined to this POSIX port.  Mutex/semaphore/message
 * queue functions are not provided on the 8051 build because the Nano kernel
 * image is code-size constrained; applications use pthread + time only.
 * SPDX-License-Identifier: MIT
 */
#include "posix.h"
#include <rthw.h>
#include <rtthread.h>

void rt_hw_board_init(void);
void rt_hw_systick_init(void);

#define POSIX_THREAD_PRIO_BASE 11

struct posix_thread {
	int used;
	int detached;
	int finished;
	void *(*entry)(void *);
	void *arg;
	void *ret;
	rt_thread_t handle;
};

static struct posix_thread threads[CONFIG_POSIX_MAX_THREADS];

static void posix_task_entry(void *arg)
{
	struct posix_thread *t = arg;
	t->ret = t->entry(t->arg);
	t->finished = 1;
	if (t->detached)
		t->used = 0;
	rt_thread_delete(rt_thread_self());
}

static struct posix_thread *alloc_thread(void)
{
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (!threads[i].used) {
			threads[i].used = 1;
			threads[i].finished = 0;
			return &threads[i];
		}
	}
	return NULL;
}

int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
		   void *(*start_routine)(void *), void *arg)
{
	struct posix_thread *t = alloc_thread();
	if (!t || !start_routine)
		return -1;
	t->entry = start_routine;
	t->arg = arg;
	t->ret = NULL;
	t->detached = attr && attr->detachstate == PTHREAD_CREATE_DETACHED;
	size_t idx = (size_t)(t - threads);
	t->handle = rt_thread_create("posix", posix_task_entry, t,
				     CONFIG_POSIX_THREAD_STACK_SIZE,
				     POSIX_THREAD_PRIO_BASE + (int)idx, 10);
	if (!t->handle) {
		t->used = 0;
		return -1;
	}
	rt_thread_startup(t->handle);
	*thread = t;
	return 0;
}

int pthread_join(pthread_t thread, void **retval)
{
	if (!thread || !thread->used)
		return -1;
	while (!thread->finished) {
		rt_thread_yield();
	}
	if (retval)
		*retval = thread->ret;
	thread->used = 0;
	return 0;
}

int pthread_detach(pthread_t thread)
{
	if (!thread || !thread->used)
		return -1;
	thread->detached = 1;
	return 0;
}

void pthread_exit(void *retval)
{
	(void)retval;
	rt_thread_delete(rt_thread_self());
	for (;;)
		;
}

pthread_t pthread_self(void)
{
	rt_thread_t cur = rt_thread_self();
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (threads[i].used && threads[i].handle == cur)
			return &threads[i];
	}
	return NULL;
}

int sched_yield(void)
{
	return rt_thread_yield() == RT_EOK ? 0 : -1;
}

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	rt_tick_t ticks = rt_tick_get();
	uint32_t ms = (uint32_t)((uint32_t)ticks * 1000u / RT_TICK_PER_SECOND);
	tp->tv_sec = (time_t)(ms / 1000u);
	tp->tv_nsec = (long)((ms % 1000u) * 1000000u);
	return 0;
}

int nanosleep(const struct timespec *req, struct timespec *rem)
{
	(void)rem;
	if (!req)
		return -1;
	uint32_t ms = (uint32_t)req->tv_sec * 1000u +
		      (uint32_t)req->tv_nsec / 1000000u;
	rt_thread_mdelay(ms);
	return 0;
}

int usleep(useconds_t usec)
{
	rt_thread_mdelay(usec / 1000u);
	return 0;
}

static void posix_main_task(void *arg)
{
	rt_hw_systick_init();
	int (*entry)(void) = (int (*)(void))arg;
	if (entry)
		entry();
	rt_thread_delete(rt_thread_self());
}

void rtos_kernel_init(void)
{
	rt_hw_board_init();
	rt_system_timer_init();
	rt_system_scheduler_init();
}

void rtos_kernel_run(int (*entry)(void))
{
	rt_thread_t main_thread = rt_thread_create(
		"main", posix_main_task, (void *)entry,
		RT_MAIN_THREAD_STACK_SIZE, RT_MAIN_THREAD_PRIORITY, 10);
	if (main_thread)
		rt_thread_startup(main_thread);
	rt_system_scheduler_start();
	for (;;)
		;
}
