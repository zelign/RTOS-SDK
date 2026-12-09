/*
 * POSIX compatibility layer -- RT-Thread Nano port.
 * SPDX-License-Identifier: MIT
 */

#include "posix.h"
#include <rtthread.h>

#define POSIX_THREAD_PRIO_BASE 11
#define POSIX_STACK_SIZE CONFIG_POSIX_THREAD_STACK_SIZE

struct posix_thread {
	int used;
	int detached;
	void *(*entry)(void *);
	void *arg;
	void *ret;
	rt_thread_t handle;
	rt_sem_t done;
};

struct posix_mutex {
	int used;
	rt_mutex_t handle;
};

struct posix_sem {
	int used;
	rt_sem_t handle;
};

struct posix_mqueue {
	int used;
	rt_mq_t handle;
};

static struct posix_thread threads[CONFIG_POSIX_MAX_THREADS];
static struct posix_mutex mutexes[CONFIG_POSIX_MAX_MUTEXES];
static struct posix_sem sems[CONFIG_POSIX_MAX_SEMAPHORES];
static struct posix_mqueue mqueues[CONFIG_POSIX_MAX_MQUEUES];

static void posix_task_entry(void *arg)
{
	struct posix_thread *t = arg;
	t->ret = t->entry(t->arg);
	if (t->done)
		rt_sem_release(t->done);
	if (t->detached)
		t->used = 0;
	rt_thread_delete(rt_thread_self());
}

static struct posix_thread *alloc_thread(void)
{
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (!threads[i].used) {
			threads[i].used = 1;
			return &threads[i];
		}
	}
	return NULL;
}

int rtos_thread_create(rtos_thread_t *thread, const void *attr,
		   void *(*start_routine)(void *), void *arg)
{
	(void)attr;
	struct posix_thread *t = alloc_thread();
	if (!t || !start_routine)
		return -1;
	t->entry = start_routine;
	t->arg = arg;
	t->ret = NULL;
	t->detached = 0;
	t->done = rt_sem_create("pjoin", 0, RT_IPC_FLAG_FIFO);
	if (!t->done) {
		t->used = 0;
		return -1;
	}
	size_t idx = (size_t)(t - threads);
	t->handle = rt_thread_create("posix", posix_task_entry, t,
				     POSIX_STACK_SIZE,
				     POSIX_THREAD_PRIO_BASE + (int)idx, 10);
	if (!t->handle) {
		rt_sem_delete(t->done);
		t->used = 0;
		return -1;
	}
	rt_thread_startup(t->handle);
	*thread = t;
	return 0;
}

int rtos_thread_join(rtos_thread_t thread, void **retval)
{
	if (!thread || !thread->used)
		return -1;
	if (rt_sem_take(thread->done, RT_WAITING_FOREVER) != RT_EOK)
		return -1;
	if (retval)
		*retval = thread->ret;
	rt_sem_delete(thread->done);
	thread->used = 0;
	return 0;
}

int rtos_thread_detach(rtos_thread_t thread)
{
	if (!thread || !thread->used)
		return -1;
	thread->detached = 1;
	return 0;
}

void rtos_thread_exit(void *retval)
{
	(void)retval;
	rt_thread_delete(rt_thread_self());
	for (;;)
		;
}

int rtos_mutex_init(rtos_mutex_t *mutex, const void *attr)
{
	(void)attr;
	if (!mutex)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_MUTEXES; i++) {
		if (!mutexes[i].used) {
			mutexes[i].handle = rt_mutex_create("pmutex",
							    RT_IPC_FLAG_PRIO);
			if (!mutexes[i].handle)
				return -1;
			mutexes[i].used = 1;
			*mutex = &mutexes[i];
			return 0;
		}
	}
	return -1;
}

int rtos_mutex_destroy(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	rt_mutex_delete((*mutex)->handle);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int rtos_mutex_lock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return rt_mutex_take((*mutex)->handle, RT_WAITING_FOREVER) == RT_EOK ?
		       0 :
		       -1;
}

int rtos_mutex_unlock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return rt_mutex_release((*mutex)->handle) == RT_EOK ? 0 : -1;
}

int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value)
{
	(void)pshared;
	if (!sem)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_SEMAPHORES; i++) {
		if (!sems[i].used) {
			sems[i].handle = rt_sem_create("psem", value,
						       RT_IPC_FLAG_FIFO);
			if (!sems[i].handle)
				return -1;
			sems[i].used = 1;
			*sem = &sems[i];
			return 0;
		}
	}
	return -1;
}

int rtos_sem_destroy(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	rt_sem_delete((*sem)->handle);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int rtos_sem_wait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_take((*sem)->handle, RT_WAITING_FOREVER) == RT_EOK ?
		       0 :
		       -1;
}

int rtos_sem_trywait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_take((*sem)->handle, 0) == RT_EOK ? 0 : -1;
}

int rtos_sem_post(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_release((*sem)->handle) == RT_EOK ? 0 : -1;
}

rtos_mqd_t rtos_mq_open(const char *name, int oflag, ...)
{
	(void)name;
	(void)oflag;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_MQUEUES; i++) {
		if (!mqueues[i].used) {
			mqueues[i].handle = rt_mq_create("pmq",
							 CONFIG_POSIX_MQ_MSGSIZE,
							 CONFIG_POSIX_MQ_MAXMSG,
							 RT_IPC_FLAG_FIFO);
			if (!mqueues[i].handle)
				return NULL;
			mqueues[i].used = 1;
			return &mqueues[i];
		}
	}
	return NULL;
}

int rtos_mq_close(rtos_mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	rt_mq_delete(mqdes->handle);
	mqdes->used = 0;
	return 0;
}

int rtos_mq_unlink(const char *name)
{
	(void)name;
	return 0;
}

int rtos_mq_send(rtos_mqd_t mqdes, const char *msg_ptr, size_t msg_len,
	    unsigned int msg_prio)
{
	(void)msg_prio;
	if (!mqdes || !msg_ptr)
		return -1;
	char buf[CONFIG_POSIX_MQ_MSGSIZE] = { 0 };
	if (msg_len > sizeof(buf))
		msg_len = sizeof(buf);
	for (size_t i = 0; i < msg_len; i++)
		buf[i] = msg_ptr[i];
	return rt_mq_send(mqdes->handle, buf, sizeof(buf)) == RT_EOK ? 0 : -1;
}

long rtos_mq_receive(rtos_mqd_t mqdes, char *msg_ptr, size_t msg_len,
		unsigned int *msg_prio)
{
	(void)msg_prio;
	if (!mqdes || !msg_ptr || msg_len < CONFIG_POSIX_MQ_MSGSIZE)
		return -1;
	char buf[CONFIG_POSIX_MQ_MSGSIZE];
	if (rt_mq_recv(mqdes->handle, buf, sizeof(buf),
		       RT_WAITING_FOREVER) != RT_EOK)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MQ_MSGSIZE; i++)
		msg_ptr[i] = buf[i];
	return (long)CONFIG_POSIX_MQ_MSGSIZE;
}

int rtos_clock_gettime(int clock_id, struct rtos_timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	rt_tick_t ticks = rt_tick_get();
	uint32_t ms = (uint32_t)((uint64_t)ticks * 1000u / RT_TICK_PER_SECOND);
	tp->tv_sec = (posix_time_t)(ms / 1000u);
	tp->tv_nsec = (long)((ms % 1000u) * 1000000u);
	return 0;
}

int rtos_nanosleep(const struct rtos_timespec *req, struct rtos_timespec *rem)
{
	(void)rem;
	if (!req)
		return -1;
	uint32_t ms = (uint32_t)req->tv_sec * 1000u +
		      (uint32_t)req->tv_nsec / 1000000u;
	rt_thread_mdelay(ms);
	return 0;
}

int rtos_usleep(unsigned int usec)
{
	rt_thread_mdelay(usec / 1000u);
	return 0;
}

static void posix_main_task(void *arg)
{
	rt_hw_systick_init();
	int (*entry)(void) = arg;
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
