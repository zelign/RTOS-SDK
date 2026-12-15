/*
 * Kernel-independent POSIX attribute and time helpers.
 * SPDX-License-Identifier: MIT
 */
#include "posix.h"

int pthread_equal(pthread_t t1, pthread_t t2)
{
	return t1 == t2;
}

int pthread_attr_init(pthread_attr_t *attr)
{
	if (!attr)
		return -1;
	attr->detachstate = PTHREAD_CREATE_JOINABLE;
	attr->stacksize = CONFIG_POSIX_THREAD_STACK_SIZE;
	attr->inheritsched = PTHREAD_INHERIT_SCHED;
	attr->schedpolicy = 0;
	attr->schedparam.sched_priority = 0;
	return 0;
}

int pthread_attr_destroy(pthread_attr_t *attr)
{
	(void)attr;
	return 0;
}

int pthread_attr_setdetachstate(pthread_attr_t *attr, int detachstate)
{
	if (!attr)
		return -1;
	attr->detachstate = detachstate;
	return 0;
}

int pthread_attr_getdetachstate(const pthread_attr_t *attr, int *detachstate)
{
	if (!attr || !detachstate)
		return -1;
	*detachstate = attr->detachstate;
	return 0;
}

int pthread_attr_setstacksize(pthread_attr_t *attr, size_t stacksize)
{
	if (!attr || !stacksize)
		return -1;
	attr->stacksize = stacksize;
	return 0;
}

int pthread_attr_getstacksize(const pthread_attr_t *attr, size_t *stacksize)
{
	if (!attr || !stacksize)
		return -1;
	*stacksize = attr->stacksize;
	return 0;
}

int pthread_attr_setinheritsched(pthread_attr_t *attr, int inheritsched)
{
	if (!attr)
		return -1;
	attr->inheritsched = inheritsched;
	return 0;
}

int pthread_attr_getinheritsched(const pthread_attr_t *attr, int *inheritsched)
{
	if (!attr || !inheritsched)
		return -1;
	*inheritsched = attr->inheritsched;
	return 0;
}

int pthread_attr_setschedparam(pthread_attr_t *attr,
			       const struct sched_param *param)
{
	if (!attr || !param)
		return -1;
	attr->schedparam = *param;
	return 0;
}

int pthread_attr_getschedparam(const pthread_attr_t *attr,
			       struct sched_param *param)
{
	if (!attr || !param)
		return -1;
	*param = attr->schedparam;
	return 0;
}

int pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
	if (!attr)
		return -1;
	attr->type = PTHREAD_MUTEX_DEFAULT;
	return 0;
}

int pthread_mutexattr_destroy(pthread_mutexattr_t *attr)
{
	(void)attr;
	return 0;
}

int pthread_mutexattr_settype(pthread_mutexattr_t *attr, int type)
{
	if (!attr)
		return -1;
	attr->type = type;
	return 0;
}

int pthread_mutexattr_gettype(const pthread_mutexattr_t *attr, int *type)
{
	if (!attr || !type)
		return -1;
	*type = attr->type;
	return 0;
}

int clock_getres(clockid_t clock_id, struct timespec *res)
{
	(void)clock_id;
	if (!res)
		return -1;
	res->tv_sec = 0;
	res->tv_nsec = 1000000000L / CONFIG_RTOS_TICK_HZ;
	return 0;
}

unsigned int sleep(unsigned int seconds)
{
	struct timespec req;
	struct timespec rem;
	req.tv_sec = (time_t)seconds;
	req.tv_nsec = 0;
	if (nanosleep(&req, &rem) == 0)
		return 0;
	return (unsigned int)rem.tv_sec;
}
