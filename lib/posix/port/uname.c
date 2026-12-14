/* SPDX-License-Identifier: MIT */
#include "autoconfig.h"
#include <sys/utsname.h>
#define STR_IMPL(x) #x
#define STR(x) STR_IMPL(x)

#if defined(CONFIG_FREERTOS)
#include <FreeRTOS.h>
#include <task.h>
#elif defined(CONFIG_RT_THREAD)
#include <rtthread.h>
#elif defined(CONFIG_UCOSII)
#include "board_init.h"
#include "ucos_ii.h"
#elif defined(CONFIG_UCOSIII)
#include "board_init.h"
#include <os.h>
#endif

int uname(struct utsname *name)
{
	if (!name)
		return -1;
	*name = (struct utsname){
		.sysname = CONFIG_KERNEL, .nodename = CONFIG_BOARD,
		.version = CONFIG_PRODUCT, .machine = CONFIG_SOC,
#if defined(CONFIG_FREERTOS)
		.release = tskKERNEL_VERSION_NUMBER,
#elif defined(CONFIG_RT_THREAD)
		.release = STR(RT_VERSION_MAJOR) "." STR(RT_VERSION_MINOR) "." STR(RT_VERSION_PATCH),
#else
		/* uC/OS encodes its release as XYYZZ. */
		.release = {
			'0' + OS_VERSION / 10000U, '.', '0' + OS_VERSION / 1000U % 10U,
			'0' + OS_VERSION / 100U % 10U, '.', '0' + OS_VERSION / 10U % 10U,
			'0' + OS_VERSION % 10U, 0
		},
#endif
	};
	return 0;
}
