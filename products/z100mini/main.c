/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Z100 Mini application entry point.  The same product is used by the
 * validation matrix: each defconfig selects the kernel, drivers and
 * libraries that are compiled.
 */

#include "autoconfig.h"
#include "board_init.h"
#include "system.h"
#include "device.h"

#ifdef CONFIG_POSIX
#include "posix.h"
#endif

#ifdef CONFIG_FS
#include "fs.h"
#endif

#ifdef CONFIG_USB
#include "usb_device.h"
#endif

#ifdef CONFIG_SETTINGS
#include "settings.h"
#endif

#ifdef CONFIG_POSIX

static rtos_mutex_t demo_mutex;
static rtos_sem_t demo_sem;
static rtos_mqd_t demo_mq;

static void *demo_thread(void *arg)
{
	struct rtos_timespec ts;
	unsigned int value = (unsigned int)(uintptr_t)arg;
	char msg[CONFIG_POSIX_MQ_MSGSIZE] = "hello";
	char rx[CONFIG_POSIX_MQ_MSGSIZE];

	printf("[posix] worker %u started\n", value);

	rtos_mutex_lock(&demo_mutex);
	rtos_clock_gettime(RTOS_CLOCK_MONOTONIC, &ts);
	printf("[posix] tick=%ds %dns\n", (int)ts.tv_sec, (int)ts.tv_nsec);
	rtos_usleep(2 * 1000);
	rtos_mutex_unlock(&demo_mutex);

	rtos_sem_post(&demo_sem);
	if (rtos_mq_send(demo_mq, msg, sizeof(msg), 1) == 0) {
		if (rtos_mq_receive(demo_mq, rx, sizeof(rx), NULL) > 0)
			printf("[posix] mq echoed: %s\n", rx);
	}

	printf("[posix] worker %u exiting\n", value);
	return (void *)(uintptr_t)(value + 1);
}

static int posix_demo(void)
{
	rtos_thread_t thread;
	void *ret = NULL;

	rtos_mutex_init(&demo_mutex, NULL);
	rtos_sem_init(&demo_sem, 0, 0);
	demo_mq = rtos_mq_open("demo", 0);

	if (rtos_thread_create(&thread, NULL, demo_thread, (void *)7) != 0) {
		printf("[posix] rtos_thread_create failed\n");
		return -1;
	}

	rtos_sem_wait(&demo_sem);
	rtos_thread_join(thread, &ret);
	printf("[posix] joined, result=%lu\n", (unsigned long)(uintptr_t)ret);
	return 0;
}

#endif /* CONFIG_POSIX */

static void library_probe(void)
{
#ifdef CONFIG_FS
	if (fs_mount_default() == 0) {
		printf("[fs] mounted %s\n", CONFIG_FS_NAME);
		fs_selftest();
	}
#endif

#ifdef CONFIG_SETTINGS
	settings_init();
	settings_set("boot.count", "1", 1);
	{
		char value[CONFIG_SETTINGS_MAX_VALUE_SIZE] = { 0 };
		if (settings_get("boot.count", value, sizeof(value)) > 0)
			printf("[settings] boot.count=%s\n", value);
	}
#endif

#ifdef CONFIG_USB
	if (usb_device_init() == 0)
		printf("[usb] %s initialized\n", CONFIG_USB_STACK);
#endif
}

int main(void)
{
	app_init();
	printf("\nRTOS-SDK Z100 Mini\n");
	printf("board=%s kernel=%s\n", CONFIG_BOARD, CONFIG_KERNEL);

	library_probe();

#ifdef CONFIG_POSIX
	rtos_kernel_init();
	rtos_kernel_run(posix_demo);
#else
	printf("[bare] no kernel selected, idle loop\n");
	while (1) {
		__asm volatile("wfi");
	}
#endif

	return 0;
}
