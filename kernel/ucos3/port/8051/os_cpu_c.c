/*
 * uC/OS-III 8051 port support.  Build-only: context switching and the tick
 * are not hardware-validated.
 */
#define OS_CPU_GLOBALS
#include <os.h>

CPU_STK *OS_CPU_ExceptStkBase;

CPU_STK *OSTaskStkInit(OS_TASK_PTR p_task, void *p_arg, CPU_STK *p_stk_base,
                       CPU_STK *p_stk_limit, CPU_STK_SIZE stk_size,
                       OS_OPT opt)
{
	(void)p_task; (void)p_arg; (void)p_stk_limit; (void)stk_size; (void)opt;
	return p_stk_base;
}

void OSStartHighRdy(void) { for (;;) ; }
void OSCtxSw(void) {}
void OSIntCtxSw(void) {}
void OS_CPU_SysTickInit(CPU_INT32U cnts) { (void)cnts; }
void OS_CPU_SysTickInitFreq(CPU_INT32U cpu_freq) { (void)cpu_freq; }
void OS_CPU_SysTickHandler(void) {}
void OS_CPU_PendSVHandler(void) {}
void OSInitHook(void) {}
void OSTaskCreateHook(OS_TCB *p_tcb) { (void)p_tcb; }
void OSTaskDelHook(OS_TCB *p_tcb) { (void)p_tcb; }
void OSTaskReturnHook(OS_TCB *p_tcb) { (void)p_tcb; }
void OSTaskStatHook(void) {}
void OSTaskSwHook(void) {}
void OSTimeTickHook(void) {}
void OSIdleTaskHook(void) {}

void CPU_Init(void) {}
void CPU_TS_TmrInit(void) {}
CPU_TS CPU_TS_TmrRd(void) { return 0; }
CPU_TS CPU_TS_Get32(void) { return 0; }
CPU_INT08U CPU_CntLeadZeros(CPU_DATA val)
{
	CPU_INT08U n = 0;
	if (val == 0)
		return (CPU_INT08U)(sizeof(CPU_DATA) * 8u);
	while (!(val & 0x8000u)) {
		val <<= 1;
		n++;
	}
	return n;
}
