/*
 * uC/OS-II 8051 port support.  The context-switch entry points are minimal
 * build-compatible stubs; hardware scheduling is not validated.
 */
#define OS_CPU_GLOBALS
#include "ucos_ii.h"

OS_STK *OSTaskStkInit(void (*task)(void *pd), void *p_arg, OS_STK *ptos,
                      INT16U opt)
{
	(void)task;
	(void)p_arg;
	(void)opt;
	return ptos;
}

void OSStartHighRdy(void)
{
	for (;;)
		;
}

void OSCtxSw(void)
{
}

void OSIntCtxSw(void)
{
}

void OSInitHookBegin(void) {}
void OSInitHookEnd(void) {}
void OSTaskCreateHook(OS_TCB *ptcb) { (void)ptcb; }
void OSTaskDelHook(OS_TCB *ptcb) { (void)ptcb; }
void OSTaskIdleHook(void) {}
void OSTaskReturnHook(OS_TCB *ptcb) { (void)ptcb; }
void OSTaskStatHook(void) {}
void OSTaskSwHook(void) {}
void OSTCBInitHook(OS_TCB *ptcb) { (void)ptcb; }
void OSTimeTickHook(void) {}
