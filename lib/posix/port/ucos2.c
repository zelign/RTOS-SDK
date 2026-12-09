/*
 * POSIX compatibility layer -- uC/OS-II port.
 * SPDX-License-Identifier: MIT
 */

#include "posix.h"
#include "board_init.h"
#include "ucos_ii.h"

#define POSIX_TASK_PRIO_BASE 10u
#define POSIX_MUTEX_PRIO_BASE (OS_LOWEST_PRIO - 1u)
#define POSIX_STACK_WORDS (CONFIG_POSIX_THREAD_STACK_SIZE / sizeof(OS_STK))

struct posix_thread {
	int used;
	int detached;
	void *(*entry)(void *);
	void *arg;
	void *ret;
	OS_TCB tcb;
	OS_STK stack[POSIX_STACK_WORDS];
	OS_EVENT *done;
};

struct posix_mutex {
	int used;
	OS_EVENT *handle;
};

struct posix_sem {
	int used;
	OS_EVENT *handle;
};

struct posix_mqueue {
	int used;
	OS_EVENT *handle;
	void *entries[CONFIG_POSIX_MQ_MAXMSG];
	char buffers[CONFIG_POSIX_MQ_MAXMSG][CONFIG_POSIX_MQ_MSGSIZE];
	uint8_t busy[CONFIG_POSIX_MQ_MAXMSG];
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
		OSSemPost(t->done);
	if (t->detached)
		t->used = 0;
	OSTaskDel(OS_PRIO_SELF);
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
	t->done = OSSemCreate(0);
	if (!t->done) {
		t->used = 0;
		return -1;
	}
	size_t idx = (size_t)(t - threads);
	INT8U err = OSTaskCreate(posix_task_entry, t,
				 &t->stack[POSIX_STACK_WORDS - 1],
				 POSIX_TASK_PRIO_BASE + (INT8U)idx);
	if (err != OS_ERR_NONE) {
		OSSemDel(t->done, OS_DEL_ALWAYS, &err);
		t->used = 0;
		return -1;
	}
	*thread = t;
	return 0;
}

int rtos_thread_join(rtos_thread_t thread, void **retval)
{
	if (!thread || !thread->used)
		return -1;
	INT8U err;
	OSSemPend(thread->done, 0, &err);
	if (err != OS_ERR_NONE)
		return -1;
	if (retval)
		*retval = thread->ret;
	OSSemDel(thread->done, OS_DEL_ALWAYS, &err);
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
	OSTaskDel(OS_PRIO_SELF);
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
			INT8U err;
			INT8U prio = (INT8U)(POSIX_MUTEX_PRIO_BASE - i);
			mutexes[i].handle = OSMutexCreate(prio, &err);
			if (!mutexes[i].handle || err != OS_ERR_NONE)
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
	INT8U err;
	OSMutexDel((*mutex)->handle, OS_DEL_ALWAYS, &err);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int rtos_mutex_lock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	INT8U err;
	OSMutexPend((*mutex)->handle, 0, &err);
	return err == OS_ERR_NONE ? 0 : -1;
}

int rtos_mutex_unlock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	OSMutexPost((*mutex)->handle);
	return 0;
}

int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value)
{
	(void)pshared;
	if (!sem)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_SEMAPHORES; i++) {
		if (!sems[i].used) {
			sems[i].handle = OSSemCreate((INT16U)value);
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
	INT8U err;
	OSSemDel((*sem)->handle, OS_DEL_ALWAYS, &err);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int rtos_sem_wait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT8U err;
	OSSemPend((*sem)->handle, 0, &err);
	return err == OS_ERR_NONE ? 0 : -1;
}

int rtos_sem_trywait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT16U cnt = OSSemAccept((*sem)->handle);
	return cnt > 0 ? 0 : -1;
}

int rtos_sem_post(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT8U err = OSSemPost((*sem)->handle);
	return err == OS_ERR_NONE ? 0 : -1;
}

rtos_mqd_t rtos_mq_open(const char *name, int oflag, ...)
{
	(void)name;
	(void)oflag;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_MQUEUES; i++) {
		if (!mqueues[i].used) {
			mqueues[i].used = 1;
			mqueues[i].handle = OSQCreate(mqueues[i].entries,
						      CONFIG_POSIX_MQ_MAXMSG);
			if (!mqueues[i].handle) {
				mqueues[i].used = 0;
				return NULL;
			}
			for (size_t j = 0; j < CONFIG_POSIX_MQ_MAXMSG; j++)
				mqueues[i].busy[j] = 0;
			return &mqueues[i];
		}
	}
	return NULL;
}

int rtos_mq_close(rtos_mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	INT8U err;
	OSQDel(mqdes->handle, OS_DEL_ALWAYS, &err);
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
	if (!mqdes || !msg_ptr || !mqdes->handle)
		return -1;
	if (msg_len > CONFIG_POSIX_MQ_MSGSIZE)
		msg_len = CONFIG_POSIX_MQ_MSGSIZE;
	for (size_t i = 0; i < CONFIG_POSIX_MQ_MAXMSG; i++) {
		if (!mqdes->busy[i]) {
			mqdes->busy[i] = 1;
			for (size_t j = 0; j < msg_len; j++)
				mqdes->buffers[i][j] = msg_ptr[j];
			if (OSQPost(mqdes->handle, mqdes->buffers[i]) !=
			    OS_ERR_NONE) {
				mqdes->busy[i] = 0;
				return -1;
			}
			return 0;
		}
	}
	return -1;
}

long rtos_mq_receive(rtos_mqd_t mqdes, char *msg_ptr, size_t msg_len,
		unsigned int *msg_prio)
{
	(void)msg_prio;
	if (!mqdes || !msg_ptr || !mqdes->handle)
		return -1;
	if (msg_len < CONFIG_POSIX_MQ_MSGSIZE)
		return -1;
	INT8U err;
	char *buf = OSQPend(mqdes->handle, 0, &err);
	if (err != OS_ERR_NONE || !buf)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MQ_MSGSIZE; i++)
		msg_ptr[i] = buf[i];
	for (size_t i = 0; i < CONFIG_POSIX_MQ_MAXMSG; i++) {
		if (buf == mqdes->buffers[i]) {
			mqdes->busy[i] = 0;
			break;
		}
	}
	return (long)CONFIG_POSIX_MQ_MSGSIZE;
}

int rtos_clock_gettime(int clock_id, struct rtos_timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	INT32U ticks = OSTimeGet();
	uint32_t ms = (uint32_t)((uint64_t)ticks * 1000u / OS_TICKS_PER_SEC);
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
	INT16U ticks = (INT16U)(ms * OS_TICKS_PER_SEC / 1000u);
	if (ticks == 0 && (ms > 0 || req->tv_nsec > 0))
		ticks = 1;
	OSTimeDly(ticks);
	return 0;
}

int rtos_usleep(unsigned int usec)
{
	INT16U ticks = (INT16U)(usec * OS_TICKS_PER_SEC / 1000000u);
	if (ticks == 0 && usec > 0)
		ticks = 1;
	OSTimeDly(ticks);
	return 0;
}

static void posix_main_task(void *arg)
{
	OS_CPU_SysTickInitFreq((INT32U)SystemCoreClock);
	int (*entry)(void) = arg;
	entry();
	OSTaskDel(OS_PRIO_SELF);
}

void rtos_kernel_init(void)
{
	OSInit();
}

void rtos_kernel_run(int (*entry)(void))
{
	static OS_TCB tcb;
	static OS_STK stack[POSIX_STACK_WORDS];
	INT8U err;

	OSTaskCreate(posix_main_task, (void *)entry, &stack[POSIX_STACK_WORDS - 1],
		     POSIX_TASK_PRIO_BASE - 1u);
	(void)err;
	OSStart();
	for (;;)
		;
}
