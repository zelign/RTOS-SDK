#ifndef RT_CONFIG_H__
#define RT_CONFIG_H__
#include "autoconfig.h"
#define RT_NAME_MAX 4
#define RT_ALIGN_SIZE 4
#define RT_THREAD_PRIORITY_MAX 8
#define RT_TICK_PER_SECOND 100
#define RT_DEBUG 0
#define RT_USING_NANO
#define RT_USING_HEAP
#define RT_USING_SMALL_MEM
#define RT_USING_MEMPOOL
#define RT_CPUS_NR 1
#define RT_BACKTRACE_LEVEL_MAX_NR 0
#define RT_MAIN_THREAD_STACK_SIZE 128
#define RT_MAIN_THREAD_PRIORITY 2
#endif
