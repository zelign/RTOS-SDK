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

enum device_state_status {
	DEVICE_STATE_UNINITIALIZED = 0,
	DEVICE_STATE_INITIALIZING,
	DEVICE_STATE_READY,
	DEVICE_STATE_FAILED,
};

/* Runtime state lives in writable RAM; device descriptors can stay in flash. */
struct device_state {
	volatile enum device_state_status status;
	int init_result;
};

struct device {
	const char *name;
	const void *config;
	void *data;
	const void *api;
	device_init_fn init;
	enum device_init_level level;
	struct device_state *state;
};

#define DEVICE_DEFINE(dev_symbol, instance_name, init_fn, cfg_ptr, data_ptr, \
		      api_ptr, init_level) \
	static struct device_state dev_symbol##_state; \
	static const struct device dev_symbol##_device = { \
		.name = (instance_name), \
		.config = (cfg_ptr), \
		.data = (data_ptr), \
		.api = (api_ptr), \
		.init = (init_fn), \
		.level = (init_level), \
		.state = &dev_symbol##_state, \
	}; \
	static const struct device *const dev_symbol##_device_ptr \
		__attribute__((used, section(".device"))) = \
			&dev_symbol##_device

int device_init(const struct device *dev);
int device_init_all(void);
const struct device *device_at(size_t index);
const struct device *device_get_binding(const char *name);
int device_is_ready(const struct device *dev);
int device_get_init_result(const struct device *dev);

#ifdef __cplusplus
}
#endif

#endif /* __DEVICE_H__ */
