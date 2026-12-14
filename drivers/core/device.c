/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 */

#include "device.h"
#include "initcall.h"
#include <string.h>

extern const struct device *_device_start[];
extern const struct device *_device_end[];

const struct device *device_at(size_t index)
{
	return index < (size_t)(_device_end - _device_start) ? _device_start[index] : NULL;
}

int device_init(const struct device *dev)
{
	if (!dev || !dev->state)
		return -1;
	if (dev->state->status == DEVICE_STATE_READY)
		return 0;
	if (dev->state->status == DEVICE_STATE_FAILED)
		return dev->state->init_result;
	if (dev->state->status == DEVICE_STATE_INITIALIZING)
		return -1;

	dev->state->status = DEVICE_STATE_INITIALIZING;
	dev->state->init_result = dev->init ? dev->init(dev) : 0;
	dev->state->status = dev->state->init_result == 0 ?
		DEVICE_STATE_READY : DEVICE_STATE_FAILED;
	return dev->state->init_result;
}

int device_init_all(void)
{
	const struct device **dev;
	int first_error = 0;

	for (int level = DEVICE_INIT_EARLY;
	     level <= DEVICE_INIT_APPLICATION; level++) {
		for (dev = _device_start; dev < _device_end; dev++) {
			if ((*dev)->level == level) {
				int ret = device_init(*dev);
				if (ret != 0 && first_error == 0)
					first_error = ret;
			}
		}
	}
	return first_error;
}

const struct device *device_get_binding(const char *name)
{
	if (!name)
		return NULL;
	const struct device *match = NULL;
	for (const struct device **dev = _device_start; dev < _device_end;
	     dev++) {
		if ((*dev)->name && strcmp((*dev)->name, name) == 0) {
			/* A duplicate runtime name is ambiguous, so fail closed. */
			if (match)
				return NULL;
			match = *dev;
		}
	}
	return match;
}

int device_is_ready(const struct device *dev)
{
	return dev && dev->state &&
		dev->state->status == DEVICE_STATE_READY;
}

int device_get_init_result(const struct device *dev)
{
	if (!dev || !dev->state)
		return -1;
	return dev->state->status == DEVICE_STATE_FAILED ?
		dev->state->init_result : 0;
}

static void device_boot_init(void)
{
	device_init_all();
}

BOOT_INIT_3(device_boot_init);
