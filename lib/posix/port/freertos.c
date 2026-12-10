/*
 * POSIX compatibility layer -- FreeRTOS port.
 * SPDX-License-Identifier: MIT
 */

#include "posix.h"
#include <FreeRTOS.h>
#include <task.h>
#include <semphr.h>
#include <queue.h>

#define POSIX_PRIO (tskIDLE_PRIORITY + 2U)

struct posix_thread {
	int used;
	int detached;
	void *(*entry)(void *);
	void *arg;
	void *ret;
	TaskHandle_t task;
	SemaphoreHandle_t done;
};

struct posix_mutex {
	int used;
	SemaphoreHandle_t handle;
};

struct posix_sem {
	int used;
	SemaphoreHandle_t handle;
};

struct posix_mqueue {
	int used;
	QueueHandle_t handle;
};

static struct posix_thread threads[CONFIG_POSIX_MAX_THREADS];
static struct posix_mutex mutexes[CONFIG_POSIX_MAX_MUTEXES];
static struct posix_sem sems[CONFIG_POSIX_MAX_SEMAPHORES];
static struct posix_mqueue mqueues[CONFIG_POSIX_MAX_MQUEUES];

static void posix_task_entry(void *pv)
{
	struct posix_thread *t = pv;
	t->ret = t->entry(t->arg);
	if (t->done)
		xSemaphoreGive(t->done);
	if (t->detached)
		t->used = 0;
	vTaskDelete(NULL);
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
	t->done = xSemaphoreCreateBinary();
	if (!t->done) {
		t->used = 0;
		return -1;
	}
	size_t stack_bytes = (attr && attr->stacksize) ? attr->stacksize :
			     CONFIG_POSIX_THREAD_STACK_SIZE;
	BaseType_t rc = xTaskCreate(posix_task_entry, "posix",
				    stack_bytes / sizeof(StackType_t),
				    t, POSIX_PRIO, &t->task);
	if (rc != pdPASS) {
		vSemaphoreDelete(t->done);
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
	if (xSemaphoreTake(thread->done, portMAX_DELAY) != pdPASS)
		return -1;
	if (retval)
		*retval = thread->ret;
	vSemaphoreDelete(thread->done);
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
	vTaskDelete(NULL);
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
			mutexes[i].used = 1;
			mutexes[i].handle = xSemaphoreCreateMutex();
			if (!mutexes[i].handle) {
				mutexes[i].used = 0;
				return -1;
			}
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
	vSemaphoreDelete((*mutex)->handle);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return xSemaphoreTake((*mutex)->handle, portMAX_DELAY) == pdPASS ? 0 : -1;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return xSemaphoreGive((*mutex)->handle) == pdPASS ? 0 : -1;
}

int sem_init(sem_t *sem, int pshared, unsigned int value)
{
	(void)pshared;
	if (!sem)
		return -1;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_SEMAPHORES; i++) {
		if (!sems[i].used) {
			sems[i].used = 1;
			sems[i].handle = xSemaphoreCreateCounting(value ? value : 1, value);
			if (!sems[i].handle) {
				sems[i].used = 0;
				return -1;
			}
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
	vSemaphoreDelete((*sem)->handle);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int sem_wait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreTake((*sem)->handle, portMAX_DELAY) == pdPASS ? 0 : -1;
}

int sem_trywait(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreTake((*sem)->handle, 0) == pdPASS ? 0 : -1;
}

int sem_post(sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreGive((*sem)->handle) == pdPASS ? 0 : -1;
}

mqd_t mq_open(const char *name, int oflag, ...)
{
	(void)name;
	(void)oflag;
	for (size_t i = 0; i < CONFIG_POSIX_MAX_MQUEUES; i++) {
		if (!mqueues[i].used) {
			mqueues[i].used = 1;
			mqueues[i].handle = xQueueCreate(CONFIG_POSIX_MQ_MAXMSG,
							 CONFIG_POSIX_MQ_MSGSIZE);
			if (!mqueues[i].handle) {
				mqueues[i].used = 0;
				return NULL;
			}
			return &mqueues[i];
		}
	}
	return NULL;
}

int mq_close(mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	vQueueDelete(mqdes->handle);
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
	if (msg_len > CONFIG_POSIX_MQ_MSGSIZE)
		msg_len = CONFIG_POSIX_MQ_MSGSIZE;
	return xQueueSend(mqdes->handle, msg_ptr, portMAX_DELAY) == pdPASS ? 0 : -1;
}

ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
		unsigned int *msg_prio)
{
	(void)msg_prio;
	if (!mqdes || !msg_ptr)
		return -1;
	if (msg_len < CONFIG_POSIX_MQ_MSGSIZE)
		return -1;
	return xQueueReceive(mqdes->handle, msg_ptr, portMAX_DELAY) == pdPASS ?
		       (long)CONFIG_POSIX_MQ_MSGSIZE :
		       -1;
}

int clock_gettime(clockid_t clock_id, struct timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	uint32_t ticks = (uint32_t)xTaskGetTickCount();
	uint32_t ms = ticks * 1000U / CONFIG_RTOS_TICK_HZ;
	tp->tv_sec = (time_t)(ms / 1000U);
	tp->tv_nsec = (long)((ms % 1000U) * 1000000U);
	return 0;
}

int nanosleep(const struct timespec *req, struct timespec *rem)
{
	(void)rem;
	if (!req)
		return -1;
	uint32_t ms = (uint32_t)req->tv_sec * 1000U +
		      (uint32_t)req->tv_nsec / 1000000U;
	TickType_t ticks = pdMS_TO_TICKS(ms);
	if (ticks == 0 && (req->tv_nsec > 0 || req->tv_sec > 0))
		ticks = 1;
	vTaskDelay(ticks);
	return 0;
}

int usleep(useconds_t usec)
{
	TickType_t ticks = pdMS_TO_TICKS(usec / 1000U);
	if (ticks == 0 && usec > 0)
		ticks = 1;
	vTaskDelay(ticks);
	return 0;
}

static int main_entry(void)
{
	return 0;
}

static int (*posix_main_entry)(void);

static void posix_main_task(void *arg)
{
	(void)arg;
	posix_main_entry();
	vTaskDelete(NULL);
}

void rtos_kernel_init(void)
{
}

void rtos_kernel_run(int (*entry)(void))
{
	posix_main_entry = entry ? entry : main_entry;
	xTaskCreate(posix_main_task, "main",
		    CONFIG_POSIX_THREAD_STACK_SIZE / sizeof(StackType_t),
		    NULL, POSIX_PRIO + 1U, NULL);
	vTaskStartScheduler();
	for (;;)
		;
}

pthread_t pthread_self(void)
{
	TaskHandle_t cur = xTaskGetCurrentTaskHandle();
	for (size_t i = 0; i < CONFIG_POSIX_MAX_THREADS; i++) {
		if (threads[i].used && threads[i].task == cur)
			return &threads[i];
	}
	return NULL;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return xSemaphoreTake((*mutex)->handle, 0) == pdPASS ? 0 : -1;
}

int sem_getvalue(sem_t *sem, int *sval)
{
	if (!sem || !*sem || !sval)
		return -1;
	*sval = (int)uxSemaphoreGetCount((*sem)->handle);
	return 0;
}

int sched_yield(void)
{
	taskYIELD();
	return 0;
}

int mq_getattr(mqd_t mqdes, struct mq_attr *attr)
{
	if (!mqdes || !attr)
		return -1;
	attr->mq_flags = 0;
	attr->mq_maxmsg = CONFIG_POSIX_MQ_MAXMSG;
	attr->mq_msgsize = CONFIG_POSIX_MQ_MSGSIZE;
	attr->mq_curmsgs = (long)uxQueueMessagesWaiting(mqdes->handle);
	return 0;
}

int mq_setattr(mqd_t mqdes, const struct mq_attr *newattr,
	       struct mq_attr *oldattr)
{
	(void)newattr;
	return mq_getattr(mqdes, oldattr);
}
