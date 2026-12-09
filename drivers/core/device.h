/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Zephyr-inspired device model without a device tree.
 *
 * A driver declares a struct device, a driver-specific API table and an init
 * callback with DEVICE_DEFINE().  Instances are collected in the .device
 * linker section and initialised by level during boot initcalls.
 */

#ifndef __DEVICE_H__
#define __DEVICE_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum device_init_level {
	DEVICE_INIT_EARLY = 0,
	DEVICE_INIT_PRE_KERNEL = 1,
	DEVICE_INIT_POST_KERNEL = 2,
	DEVICE_INIT_APPLICATION = 3,
};

struct device;

typedef int (*device_init_fn)(const struct device *dev);

struct device {
	const char *name;
	const void *config;
	void *data;
	const void *api;
	device_init_fn init;
	enum device_init_level level;
	int initialized;
};

#define DEVICE_DEFINE(dev_name, drv_name, init_fn, cfg_ptr, data_ptr, \
		      api_ptr, init_level) \
	static const struct device dev_name##_device = { \
		.name = #dev_name, \
		.config = (cfg_ptr), \
		.data = (data_ptr), \
		.api = (api_ptr), \
		.init = (init_fn), \
		.level = (init_level), \
		.initialized = 0, \
	}; \
	static const struct device *const dev_name##_device_ptr \
		__attribute__((used, section(".device"))) = \
			&dev_name##_device

int device_init(const struct device *dev);
void device_init_all(void);
const struct device *device_get_binding(const char *name);
int device_is_ready(const struct device *dev);

#ifdef __cplusplus
}
#endif

#endif /* __DEVICE_H__ */
