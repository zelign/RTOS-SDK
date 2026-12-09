/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "initcall.h"
#include <string.h>

extern const struct device *_device_start[];
extern const struct device *_device_end[];

int device_init(const struct device *dev)
{
	if (!dev)
		return -1;
	if (dev->initialized)
		return 0;
	if (dev->init) {
		int ret = dev->init(dev);
		if (ret != 0)
			return ret;
	}
	((struct device *)dev)->initialized = 1;
	return 0;
}

void device_init_all(void)
{
	const struct device **dev;
	for (int level = DEVICE_INIT_EARLY;
	     level <= DEVICE_INIT_APPLICATION; level++) {
		for (dev = _device_start; dev < _device_end; dev++) {
			if ((*dev)->level == level)
				device_init(*dev);
		}
	}
}

const struct device *device_get_binding(const char *name)
{
	if (!name)
		return NULL;
	for (const struct device **dev = _device_start; dev < _device_end;
	     dev++) {
		if (strcmp((*dev)->name, name) == 0)
			return *dev;
	}
	return NULL;
}

int device_is_ready(const struct device *dev)
{
	return dev && dev->initialized;
}

static void device_boot_init(void)
{
	device_init_all();
}

BOOT_INIT_3(device_boot_init);
