/*
 * uC/OS-II 8051 (SDCC) port.
 * Build-oriented port: the context-switch entry points are provided as C
 * stubs.  The kernel compiles and links for 8051; runtime scheduling on real
 * STC89C5x hardware has not been validated.
 */
#ifndef OS_CPU_H
#define OS_CPU_H

#ifdef OS_CPU_GLOBALS
#define OS_CPU_EXT
#else
#define OS_CPU_EXT extern
#endif

#include <8052.h>

typedef unsigned char BOOLEAN;
typedef unsigned char INT8U;
typedef signed char INT8S;
typedef unsigned short INT16U;
typedef signed short INT16S;
typedef unsigned long INT32U;
typedef signed long INT32S;
typedef float FP32;
typedef double FP64;

typedef unsigned char OS_STK;
typedef unsigned char OS_CPU_SR;

#define OS_CRITICAL_METHOD 1u
#define OS_ENTER_CRITICAL() do { EA = 0; } while (0)
#define OS_EXIT_CRITICAL()  do { EA = 1; } while (0)

#define OS_STK_GROWTH 0u
#define OS_TASK_SW() OSCtxSw()

void OSCtxSw(void);
void OSIntCtxSw(void);
void OSStartHighRdy(void);
OS_STK *OSTaskStkInit(void (*task)(void *pd), void *p_arg, OS_STK *ptos,
                      INT16U opt);

#endif
