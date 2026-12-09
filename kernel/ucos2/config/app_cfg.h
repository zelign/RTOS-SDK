/*
 * uC/OS-II application configuration for the SDK Cortex-M3/M4 port.
 * SPDX-License-Identifier: MIT
 */
#ifndef _APP_CFG_H_
#define _APP_CFG_H_

#include "autoconfig.h"

#define CPU_CFG_KA_IPL_BOUNDARY 8u
#define CPU_CFG_NVIC_PRIO_BITS 4u

#define OS_TASK_TMR_PRIO (OS_LOWEST_PRIO - 2u)

#endif
