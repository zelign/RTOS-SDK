/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * POSIX-compatible public API for the RTOS-SDK kernel abstraction.
 *
 * The API names and signatures follow IEEE Std 1003.1 for the supported
 * subset: threads, mutexes, semaphores, message queues, clocks and delays.
 * Exactly one kernel port (FreeRTOS, uC/OS-II, uC/OS-III or RT-Thread)
 * implements the functions selected by Kconfig.
 */

#ifndef __POSIX_H__
#define __POSIX_H__

#include "autoconfig.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if !defined(_TIME_T_DECLARED) && !defined(__time_t_defined)
#define _TIME_T_DECLARED
#define __time_t_defined
typedef long time_t;
#endif

#if !defined(_CLOCKID_T_DECLARED) && !defined(__clockid_t_defined)
#define _CLOCKID_T_DECLARED
#define __clockid_t_defined
typedef int clockid_t;
#endif

#if !defined(_SYS__TIMESPEC_H_) && !defined(__timespec_defined)
#define _SYS__TIMESPEC_H_
#define __timespec_defined
struct timespec {
	time_t tv_sec;
	long tv_nsec;
};
#endif

#if !defined(_SSIZE_T_DECLARED) && !defined(__ssize_t_defined)
#define _SSIZE_T_DECLARED
#define __ssize_t_defined
typedef long ssize_t;
#endif

typedef unsigned int useconds_t;

/* Opaque POSIX handles.  The representation is implementation-defined. */
typedef struct posix_thread *pthread_t;
typedef struct posix_mutex *pthread_mutex_t;
typedef struct posix_sem *sem_t;
typedef struct posix_mqueue *mqd_t;

#define PTHREAD_CREATE_JOINABLE 0
#define PTHREAD_CREATE_DETACHED 1

#define PTHREAD_MUTEX_NORMAL 0
#define PTHREAD_MUTEX_RECURSIVE 1
#define PTHREAD_MUTEX_ERRORCHECK 2
#define PTHREAD_MUTEX_DEFAULT PTHREAD_MUTEX_NORMAL

#define PTHREAD_INHERIT_SCHED 0
#define PTHREAD_EXPLICIT_SCHED 1
#define PTHREAD_SCOPE_SYSTEM 0
#define PTHREAD_SCOPE_PROCESS 1

#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1

#define MQ_PRIO_MAX 32768
#define MQ_MAXMSG CONFIG_POSIX_MQ_MAXMSG
#define MQ_MSGSIZE CONFIG_POSIX_MQ_MSGSIZE

struct sched_param {
	int sched_priority;
};

struct mq_attr {
	long mq_flags;
	long mq_maxmsg;
	long mq_msgsize;
	long mq_curmsgs;
};

typedef struct {
	int detachstate;
	size_t stacksize;
	int inheritsched;
	int schedpolicy;
	struct sched_param schedparam;
} pthread_attr_t;

typedef struct {
	int type;
} pthread_mutexattr_t;

/* Kernel lifecycle (not a POSIX API). */
void rtos_kernel_init(void);
void rtos_kernel_run(int (*entry)(void));

/* ---- pthread.h --------------------------------------------------------- */
int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
		   void *(*start_routine)(void *), void *arg);
int pthread_join(pthread_t thread, void **retval);
int pthread_detach(pthread_t thread);
void pthread_exit(void *retval);
pthread_t pthread_self(void);
int pthread_equal(pthread_t t1, pthread_t t2);

int pthread_attr_init(pthread_attr_t *attr);
int pthread_attr_destroy(pthread_attr_t *attr);
int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate);
int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate);
int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize);
int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize);
int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched);
int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched);
int pthread_attr_setschedparam(pthread_attr_t *attr,
			       const struct sched_param *param);
int pthread_attr_getschedparam(const pthread_attr_t *attr,
			       struct sched_param *param);

/* ---- pthread mutex ----------------------------------------------------- */
int pthread_mutex_init(pthread_mutex_t *mutex,
		       const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_trylock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);

int pthread_mutexattr_init(pthread_mutexattr_t *attr);
int pthread_mutexattr_destroy(pthread_mutexattr_t *attr);
int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type);
int pthread_mutexattr_gettype(const pthread_mutexattr_t *attr, int *type);

/* ---- semaphore.h ------------------------------------------------------- */
int sem_init(sem_t *sem, int pshared, unsigned int value);
int sem_destroy(sem_t *sem);
int sem_wait(sem_t *sem);
int sem_trywait(sem_t *sem);
int sem_post(sem_t *sem);
int sem_getvalue(sem_t *sem, int *sval);

/* ---- mqueue.h ---------------------------------------------------------- */
mqd_t mq_open(const char *name, int oflag, ...);
int mq_close(mqd_t mqdes);
int mq_unlink(const char *name);
int mq_send(mqd_t mqdes, const char *msg_ptr, size_t msg_len,
	    unsigned int msg_prio);
ssize_t mq_receive(mqd_t mqdes, char *msg_ptr, size_t msg_len,
		   unsigned int *msg_prio);
int mq_getattr(mqd_t mqdes, struct mq_attr *attr);
int mq_setattr(mqd_t mqdes, const struct mq_attr *newattr,
	       struct mq_attr *oldattr);

/* ---- time.h / unistd.h ------------------------------------------------- */
int clock_gettime(clockid_t clock_id, struct timespec *tp);
int clock_getres(clockid_t clock_id, struct timespec *res);
int nanosleep(const struct timespec *req, struct timespec *rem);
int usleep(useconds_t usec);
unsigned int sleep(unsigned int seconds);
int sched_yield(void);

#ifdef __cplusplus
}
#endif

#endif /* __POSIX_H__ */
