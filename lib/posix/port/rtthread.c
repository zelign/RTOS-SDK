/*
 * POSIX compatibility layer -- RT-Thread Nano port.
 * SPDX-License-Identifier: MIT
 */

#include "posix.h"
#include <rtthread.h>

void rt_hw_board_init(void);
void rt_hw_systick_init(void);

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

int pthread_join(pthread_t thread, void **retval)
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

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr)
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

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	rt_mutex_delete((*mutex)->handle);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return rt_mutex_take((*mutex)->handle, RT_WAITING_FOREVER) == RT_EOK ?
		       0 :
		       -1;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return rt_mutex_release((*mutex)->handle) == RT_EOK ? 0 : -1;
}

int sem_init(sem_t *sem, int pshared, unsigned int value)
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

int sem_destroy(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	rt_sem_delete((*sem)->handle);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int sem_wait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_take((*sem)->handle, RT_WAITING_FOREVER) == RT_EOK ?
		       0 :
		       -1;
}

int sem_trywait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_take((*sem)->handle, 0) == RT_EOK ? 0 : -1;
}

int sem_post(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return rt_sem_release((*sem)->handle) == RT_EOK ? 0 : -1;
}

mqd_t mq_open(const char *name, int oflag, ...)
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

int mq_close(mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	rt_mq_delete(mqdes->handle);
	mqdes->used = 0;
	return 0;
}

int mq_unlink(const char *name)
{
	(void)name;
	return 0;
}

int mq_send(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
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

ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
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

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	rt_tick_t ticks = rt_tick_get();
	uint32_t ms = (uint32_t)((uint64_t)ticks * 1000u / RT_TICK_PER_SECOND);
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

pthread_t pthread_self(void)
{
	rt_thread_t cur = rt_thread_self();
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (threads[i].used && threads[i].handle == cur)
			return &threads[i];
	}
	return NULL;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return rt_mutex_take((*mutex)->handle, 0) == RT_EOK ? 0 : -1;
}

int sem_getvalue(sem_t *sem, int *sval)
{
	if (!sem || !*sem || !sval)
		return -1;
	*sval = (int)((struct rt_semaphore *)(*sem)->handle)->value;
	return 0;
}

int sched_yield(void)
{
	return rt_thread_yield() == RT_EOK ? 0 : -1;
}

int mq_getattr(mqd_t mqdes, struct mq_attr *attr)
{
	if (!mqdes || !attr)
		return -1;
	attr->mq_flags = 0;
	attr->mq_maxmsg = mqdes->handle->max_msgs;
	attr->mq_msgsize = mqdes->handle->msg_size;
	attr->mq_curmsgs = mqdes->handle->entry;
	return 0;
}

int mq_setattr(mqd_t mqdes, const struct mq_attr *newattr,
	       struct mq_attr *oldattr)
{
	(void)newattr;
	return mq_getattr(mqdes, oldattr);
}
