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
#ifdef CONFIG_CLI_LIB
#include "cli.h"
#endif

#ifdef CONFIG_POSIX
#include "posix.h"
#endif

void app_selftest(void);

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

static pthread_mutex_t demo_mutex;
static sem_t demo_sem;
static mqd_t demo_mq;

static void *demo_thread(void *arg)
{
	struct timespec ts;
	unsigned int value = (unsigned int)(uintptr_t)arg;
	char msg[CONFIG_POSIX_MQ_MSGSIZE] = "hello";
	char rx[CONFIG_POSIX_MQ_MSGSIZE];

	printf("[posix] worker %u started\n", value);

	pthread_mutex_lock(&demo_mutex);
	clock_gettime(CLOCK_MONOTONIC, &ts);
	printf("[posix] tick=%ds %dns\n", (int)ts.tv_sec, (int)ts.tv_nsec);
	usleep(2 * 1000);
	pthread_mutex_unlock(&demo_mutex);

	sem_post(&demo_sem);
	if (mq_send(demo_mq, msg, sizeof(msg), 1) == 0) {
		if (mq_receive(demo_mq, rx, sizeof(rx), NULL) > 0)
			printf("[posix] mq echoed: %s\n", rx);
	}

	printf("[posix] worker %u exiting\n", value);
	return (void *)(uintptr_t)(value + 1);
}

static int posix_demo(void)
{
	pthread_t thread;
	void *ret = NULL;

	pthread_mutex_init(&demo_mutex, NULL);
	sem_init(&demo_sem, 0, 0);
	demo_mq = mq_open("demo", 0);

	if (pthread_create(&thread, NULL, demo_thread, (void *)7) != 0) {
		printf("[posix] pthread_create failed\n");
		return -1;
	}

	sem_wait(&demo_sem);
	pthread_join(thread, &ret);
	printf("[posix] joined, result=%lu\n", (unsigned long)(uintptr_t)ret);
	return 0;
}

static void *demo_bootstrap(void *arg)
{
	(void)arg;
	posix_demo();
#ifdef CONFIG_CLI_LIB
	/* Keep the bootstrap pthread as the console worker. */
	cli_start();
	for (;;) {
		cli_poll();
		usleep(1000U);
	}
#endif
	return NULL;
}

#endif /* CONFIG_POSIX */

static void library_probe(void)
{
#ifdef CONFIG_FS
	printf("[fs] mounting %s\n", CONFIG_FS_NAME);
	int fs_ret = fs_mount_default();
	if (fs_ret == 0) {
		printf("[fs] mounted %s\n", CONFIG_FS_NAME);
		printf("[fs] self-test %s\n",
		       fs_selftest() == 0 ? "PASS" : "FAIL");
	} else {
		printf("[fs] mount FAIL (%d)\n", fs_ret);
	}
#endif

#ifdef CONFIG_SETTINGS
	printf("[settings] initializing\n");
	settings_init();
	settings_set("boot.count", "1", 1);
	{
		char value[CONFIG_SETTINGS_MAX_VALUE_SIZE] = { 0 };
		if (settings_get("boot.count", value, sizeof(value)) > 0)
			printf("[settings] boot.count=%s\n", value);
		else
			printf("[settings] get FAIL\n");
	}
#endif

#ifdef CONFIG_USB
	printf("[usb] initializing %s\n", CONFIG_USB_STACK);
	if (usb_device_init() == 0)
		printf("[usb] %s initialized\n", CONFIG_USB_STACK);
	else
		printf("[usb] %s init FAIL\n", CONFIG_USB_STACK);
#endif
}

int main(void)
{
	app_init();
	printf("\nRTOS-SDK Z100 Mini\n");
	printf("board=%s kernel=%s\n", CONFIG_BOARD, CONFIG_KERNEL);

	app_selftest();
	library_probe();

#ifdef CONFIG_POSIX
	{
		pthread_t bootstrap;
		int create_ret = pthread_create(&bootstrap, NULL, demo_bootstrap, NULL);
		printf("[posix] bootstrap create=%d\n", create_ret);
		printf("[posix] starting scheduler\n");
		pthread_exit(NULL);
	}
#else
	printf("[bare] no kernel selected, idle loop\n");
#ifdef CONFIG_CLI_LIB
	cli_start();
#endif
	while (1) {
#ifdef CONFIG_CLI_LIB
		cli_poll();
#else
		__asm volatile("wfi");
#endif
	}
#endif

	return 0;
}
