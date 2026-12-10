/*
 * uC/OS-III 8051 (SDCC) build-oriented port.
 */
#ifndef OS_CPU_H
#define OS_CPU_H

#ifdef OS_CPU_GLOBALS
#define OS_CPU_EXT
#else
#define OS_CPU_EXT extern
#endif

#include <8052.h>
#include <cpu_core.h>

#define OS_TASK_SW()        OSCtxSw()
#define OS_TASK_SW_SYNC()
#define OS_STK_GROWTH       0u
#define OS_TS_GET()         ((CPU_TS)0u)

OS_CPU_EXT CPU_STK *OS_CPU_ExceptStkBase;

void OSCtxSw(void);
void OSIntCtxSw(void);
void OSStartHighRdy(void);
void OS_CPU_SysTickInit(CPU_INT32U cnts);
void OS_CPU_SysTickInitFreq(CPU_INT32U cpu_freq);
void OS_CPU_SysTickHandler(void);
void OS_CPU_PendSVHandler(void);

#endif
