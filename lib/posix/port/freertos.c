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
	t->done = xSemaphoreCreateBinary();
	if (!t->done) {
		t->used = 0;
		return -1;
	}
	BaseType_t rc = xTaskCreate(posix_task_entry, "posix",
				    CONFIG_POSIX_THREAD_STACK_SIZE /
					    sizeof(StackType_t),
				    t, POSIX_PRIO, &t->task);
	if (rc != pdPASS) {
		vSemaphoreDelete(t->done);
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
	if (xSemaphoreTake(thread->done, portMAX_DELAY) != pdPASS)
		return -1;
	if (retval)
		*retval = thread->ret;
	vSemaphoreDelete(thread->done);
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
	vTaskDelete(NULL);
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

int rtos_mutex_destroy(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	vSemaphoreDelete((*mutex)->handle);
	(*mutex)->used = 0;
	*mutex = NULL;
	return 0;
}

int rtos_mutex_lock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return xSemaphoreTake((*mutex)->handle, portMAX_DELAY) == pdPASS ? 0 : -1;
}

int rtos_mutex_unlock(rtos_mutex_t *mutex)
{
	if (!mutex || !*mutex)
		return -1;
	return xSemaphoreGive((*mutex)->handle) == pdPASS ? 0 : -1;
}

int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value)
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

int rtos_sem_destroy(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	vSemaphoreDelete((*sem)->handle);
	(*sem)->used = 0;
	*sem = NULL;
	return 0;
}

int rtos_sem_wait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreTake((*sem)->handle, portMAX_DELAY) == pdPASS ? 0 : -1;
}

int rtos_sem_trywait(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreTake((*sem)->handle, 0) == pdPASS ? 0 : -1;
}

int rtos_sem_post(rtos_sem_t *sem)
{
	if (!sem || !*sem)
		return -1;
	return xSemaphoreGive((*sem)->handle) == pdPASS ? 0 : -1;
}

rtos_mqd_t rtos_mq_open(const char *name, int oflag, ...)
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

int rtos_mq_close(rtos_mqd_t mqdes)
{
	if (!mqdes)
		return -1;
	vQueueDelete(mqdes->handle);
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
	if (msg_len > CONFIG_POSIX_MQ_MSGSIZE)
		msg_len = CONFIG_POSIX_MQ_MSGSIZE;
	return xQueueSend(mqdes->handle, msg_ptr, portMAX_DELAY) == pdPASS ? 0 : -1;
}

long rtos_mq_receive(rtos_mqd_t mqdes, char *msg_ptr, size_t msg_len,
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

int rtos_clock_gettime(int clock_id, struct rtos_timespec *tp)
{
	(void)clock_id;
	if (!tp)
		return -1;
	uint64_t ticks = (uint64_t)xTaskGetTickCount();
	uint64_t ms = ticks * 1000U / CONFIG_RTOS_TICK_HZ;
	tp->tv_sec = (posix_time_t)(ms / 1000U);
	tp->tv_nsec = (long)((ms % 1000U) * 1000000U);
	return 0;
}

int rtos_nanosleep(const struct rtos_timespec *req, struct rtos_timespec *rem)
{
	(void)rem;
	if (!req)
		return -1;
	uint64_t ms = (uint64_t)req->tv_sec * 1000U +
		      (uint64_t)req->tv_nsec / 1000000U;
	TickType_t ticks = pdMS_TO_TICKS(ms);
	if (ticks == 0 && (req->tv_nsec > 0 || req->tv_sec > 0))
		ticks = 1;
	vTaskDelay(ticks);
	return 0;
}

int rtos_usleep(unsigned int usec)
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

static void posix_main_task(void *arg)
{
	int (*entry)(void) = arg;
	entry();
	vTaskDelete(NULL);
}

void rtos_kernel_init(void)
{
}

void rtos_kernel_run(int (*entry)(void))
{
	if (!entry)
		entry = main_entry;
	xTaskCreate(posix_main_task, "main",
		    CONFIG_POSIX_THREAD_STACK_SIZE / sizeof(StackType_t),
		    (void *)entry, POSIX_PRIO + 1U, NULL);
	vTaskStartScheduler();
	for (;;)
		;
}
