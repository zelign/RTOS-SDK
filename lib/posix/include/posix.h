/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Unified POSIX-style API.  Exactly one kernel port implements these
 * functions, selected by Kconfig.  Supported primitives: threads, mutexes,
 * semaphores, message queues, clocks and delays.
 */

#ifndef __POSIX_H__
#define __POSIX_H__

#include "autoconfig.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long posix_time_t;
typedef long posix_suseconds_t;

#ifndef __timespec_defined
#define __timespec_defined
struct rtos_timespec {
	posix_time_t tv_sec;
	long tv_nsec;
};
#endif

typedef struct posix_thread *rtos_thread_t;
typedef struct posix_mutex *rtos_mutex_t;
typedef struct posix_sem *rtos_sem_t;
typedef struct posix_mqueue *rtos_mqd_t;

#define RTOS_CLOCK_REALTIME 0
#define RTOS_CLOCK_MONOTONIC 1

/* Kernel lifecycle.  rtos_kernel_run() must start the scheduler and invoke
 * entry() from a kernel thread; it does not return. */
void rtos_kernel_init(void);
void rtos_kernel_run(int (*entry)(void));

/* Threads */
int rtos_thread_create(rtos_thread_t *thread, const void *attr,
		   void *(*start_routine)(void *), void *arg);
int rtos_thread_join(rtos_thread_t thread, void **retval);
int rtos_thread_detach(rtos_thread_t thread);
void rtos_thread_exit(void *retval);

/* Mutexes */
int rtos_mutex_init(rtos_mutex_t *mutex, const void *attr);
int rtos_mutex_destroy(rtos_mutex_t *mutex);
int rtos_mutex_lock(rtos_mutex_t *mutex);
int rtos_mutex_unlock(rtos_mutex_t *mutex);

/* Semaphores */
int rtos_sem_init(rtos_sem_t *sem, int pshared, unsigned int value);
int rtos_sem_destroy(rtos_sem_t *sem);
int rtos_sem_wait(rtos_sem_t *sem);
int rtos_sem_trywait(rtos_sem_t *sem);
int rtos_sem_post(rtos_sem_t *sem);

/* Message queues */
rtos_mqd_t rtos_mq_open(const char *name, int oflag, ...);
int rtos_mq_close(rtos_mqd_t mqdes);
int rtos_mq_unlink(const char *name);
int rtos_mq_send(rtos_mqd_t mqdes, const char *msg_ptr, size_t msg_len,
	    unsigned int msg_prio);
long rtos_mq_receive(rtos_mqd_t mqdes, char *msg_ptr, size_t msg_len,
		unsigned int *msg_prio);

/* Clock and delay */
int rtos_clock_gettime(int clock_id, struct rtos_timespec *tp);
int rtos_nanosleep(const struct rtos_timespec *req, struct rtos_timespec *rem);
int rtos_usleep(unsigned int usec);

#ifdef __cplusplus
}
#endif

#endif /* __POSIX_H__ */
