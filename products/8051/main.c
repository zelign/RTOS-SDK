/*
 * 8051 product entry point.  All kernel interaction goes through the POSIX
 * layer; no kernel-specific API is called directly.
 * SPDX-License-Identifier: MIT
 */
#include "autoconfig.h"
#include "board.h"

#if defined(CONFIG_POSIX)
#include "posix.h"

static void *app_thread(void *arg)
{
	(void)arg;
	for (;;) {
		board_led_set(1);
		usleep(500000U);
		board_led_set(0);
		usleep(500000U);
	}
	return NULL;
}
#endif

int main(void)
{
	board_init();

#if defined(CONFIG_POSIX)
	{
		pthread_t thread;
		rtos_kernel_init();
		pthread_create(&thread, NULL, app_thread, NULL);
		rtos_kernel_run(NULL);
	}
#else
	for (;;) {
		board_led_set(1);
		board_delay_ms(500);
		board_led_set(0);
		board_delay_ms(500);
	}
#endif
	return 0;
}
