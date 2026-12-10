/*
 * RT-Thread Nano kernel configuration for the SDK.
 * SPDX-License-Identifier: MIT
 */
#ifndef RT_CONFIG_H__
#define RT_CONFIG_H__

#include "autoconfig.h"

#define RT_NAME_MAX 8
#define RT_ALIGN_SIZE 8
#define RT_THREAD_PRIORITY_MAX CONFIG_RTTHREAD_MAX_PRIORITIES
#define RT_TICK_PER_SECOND CONFIG_RTOS_TICK_HZ
#define RT_DEBUG 0
#define RT_USING_NANO
#define RT_CPUS_NR 1
#define RT_BACKTRACE_LEVEL_MAX_NR 0

#define RT_USING_SEMAPHORE
#define RT_USING_MUTEX
#define RT_USING_EVENT
#define RT_USING_MAILBOX
#define RT_USING_MESSAGEQUEUE
#define RT_USING_HEAP
#define RT_USING_SMALL_MEM
#define RT_USING_MEMPOOL
#define RT_USING_CPU_FFS

#define RT_MAIN_THREAD_STACK_SIZE 2048
#define RT_MAIN_THREAD_PRIORITY 10

#endif
