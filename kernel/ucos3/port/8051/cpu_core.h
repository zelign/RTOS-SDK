/*
 * Minimal uC/CPU-compatible definitions for the 8051 build-only port.
 * SPDX-License-Identifier: MIT
 */
#ifndef CPU_CORE_H
#define CPU_CORE_H

#include <8052.h>

typedef unsigned char  CPU_INT08U;
typedef signed char    CPU_INT08S;
typedef unsigned short CPU_INT16U;
typedef signed short   CPU_INT16S;
typedef unsigned long  CPU_INT32U;
typedef signed long    CPU_INT32S;
typedef unsigned long  CPU_INT64U;
typedef signed long    CPU_INT64S;

typedef unsigned char  CPU_STK;
typedef unsigned short CPU_STK_SIZE;
typedef unsigned char  CPU_SR;
typedef unsigned long  CPU_TS;
typedef unsigned char  CPU_BOOLEAN;
typedef char           CPU_CHAR;
typedef unsigned int   CPU_DATA;
typedef unsigned int   CPU_ADDR;
typedef unsigned long  CPU_TS_TMR;
#define CPU_CORE_VERSION 13103u
#define CPU_CFG_DATA_SIZE CPU_WORD_SIZE_16
#define CPU_CFG_ADDR_SIZE CPU_WORD_SIZE_16
#define CPU_CFG_TS_EN DEF_DISABLED
#define CPU_TYPE_CREATE(a, b, c, d) \
	(((CPU_INT32U)(a) << 24) | ((CPU_INT32U)(b) << 16) | \
	 ((CPU_INT32U)(c) << 8) | (CPU_INT32U)(d))

#define CPU_TRUE       1u
#define CPU_FALSE      0u
#define DEF_ENABLED    1u
#define DEF_DISABLED   0u

#define CPU_WORD_SIZE_08 1u
#define CPU_WORD_SIZE_16 2u
#define CPU_WORD_SIZE_32 4u
#define CPU_WORD_SIZE_64 8u
#define CPU_CFG_TS_32_EN     DEF_DISABLED
#define CPU_CFG_TS_64_EN     DEF_DISABLED
#define CPU_CFG_TS_TMR_SIZE  CPU_WORD_SIZE_32
#define CPU_CFG_KA_IPL_BOUNDARY 1u
#define CPU_CFG_NVIC_PRIO_BITS  1u

#define CPU_SR_ALLOC()       CPU_SR cpu_sr = 0
#define CPU_INT_DIS() do { EA = 0; } while (0)
#define CPU_INT_EN()  do { EA = 1; } while (0)

#define CPU_CRITICAL_ENTER() do { cpu_sr = EA; EA = 0; } while (0)
#define CPU_CRITICAL_EXIT()  do { EA = cpu_sr; } while (0)

void CPU_Init(void);
void CPU_TS_TmrInit(void);
CPU_TS CPU_TS_TmrRd(void);
CPU_TS CPU_TS_Get32(void);
CPU_INT08U CPU_CntLeadZeros(CPU_DATA val);

#endif
