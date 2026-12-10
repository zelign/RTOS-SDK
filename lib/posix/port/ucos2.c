/*
 * POSIX compatibility layer -- uC/OS-II port.
 * SPDX-License-Identifier: MIT
 */

#include "posix.h"
#if !defined(__SDCC)
#include "board_init.h"
#endif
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

int pthread_join(pthread_t thread, void **retval)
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
	OSTaskDel(OS_PRIO_SELF);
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

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	INT8U err;
	OSMutexDel((*mutex)->handle, OS_DEL_ALWAYS, &err);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	INT8U err;
	OSMutexPend((*mutex)->handle, 0, &err);
	return err == OS_ERR_NONE ? 0 : -1;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	OSMutexPost((*mutex)->handle);
	return 0;
}

int sem_init(sem_t *sem, int pshared, unsigned int value)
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

int sem_destroy(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT8U err;
	OSSemDel((*sem)->handle, OS_DEL_ALWAYS, &err);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int sem_wait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT8U err;
	OSSemPend((*sem)->handle, 0, &err);
	return err == OS_ERR_NONE ? 0 : -1;
}

int sem_trywait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT16U cnt = OSSemAccept((*sem)->handle);
	return cnt > 0 ? 0 : -1;
}

int sem_post(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	INT8U err = OSSemPost((*sem)->handle);
	return err == OS_ERR_NONE ? 0 : -1;
}

mqd_t mq_open(const char *name, int oflag, ...)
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

int mq_close(mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	INT8U err;
	OSQDel(mqdes->handle, OS_DEL_ALWAYS, &err);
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

ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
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

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	INT32U ticks = OSTimeGet();
	uint32_t ms = (uint32_t)((uint32_t)ticks * 1000u / OS_TICKS_PER_SEC);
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
	INT16U ticks = (INT16U)(ms * OS_TICKS_PER_SEC / 1000u);
	if (ticks == 0 && (ms > 0 || req->tv_nsec > 0))
		ticks = 1;
	OSTimeDly(ticks);
	return 0;
}

int usleep(useconds_t usec)
{
	INT16U ticks = (INT16U)(usec * OS_TICKS_PER_SEC / 1000000u);
	if (ticks == 0 && usec > 0)
		ticks = 1;
	OSTimeDly(ticks);
	return 0;
}

static int (*posix_main_entry)(void);

static void posix_main_task(void *arg)
{
#if !defined(__SDCC)
	OS_CPU_SysTickInitFreq((INT32U)SystemCoreClock);
#endif
	(void)arg;
	posix_main_entry();
	OSTaskDel(OS_PRIO_SELF);
}

void rtos_kernel_init(void)
{
	OSInit();
}

void rtos_kernel_run(int (*entry)(void))
{
	static OS_STK stack[POSIX_STACK_WORDS];

	posix_main_entry = entry;
	OSTaskCreate(posix_main_task, NULL, &stack[POSIX_STACK_WORDS - 1],
		     POSIX_TASK_PRIO_BASE - 1u);
	OSStart();
	for (;;)
		;
}

pthread_t pthread_self(void)
{
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (threads[i].used && &threads[i].tcb == OSTCBCur)
			return &threads[i];
	}
	return NULL;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	INT8U err;
	OSMutexPend((*mutex)->handle, 1, &err);
	return err == OS_ERR_NONE ? 0 : -1;
}

int sem_getvalue(sem_t *sem, int *sval)
{
	if (!sem || !*sem || !sval)
		return -1;
	*sval = (int)((OS_EVENT *)(*sem)->handle)->OSEventCnt;
	return 0;
}

int sched_yield(void)
{
	OS_Sched();
	return 0;
}

int mq_getattr(mqd_t mqdes, struct mq_attr *attr)
{
	if (!mqdes || !attr)
		return -1;
	attr->mq_flags = 0;
	attr->mq_maxmsg = CONFIG_POSIX_MQ_MAXMSG;
	attr->mq_msgsize = CONFIG_POSIX_MQ_MSGSIZE;
	attr->mq_curmsgs = 0;
	return 0;
}

int mq_setattr(mqd_t mqdes, const struct mq_attr *newattr,
	       struct mq_attr *oldattr)
{
	(void)newattr;
	return mq_getattr(mqdes, oldattr);
}
