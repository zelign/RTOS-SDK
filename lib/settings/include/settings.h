/*
 * Settings key/value facade.
 * SPDX-License-Identifier: MIT
 */
#ifndef __SETTINGS_H__
#define __SETTINGS_H__

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*settings_iter_cb)(const char *key, const void *value,
				size_t len, void *arg);

int settings_init(void);
int settings_set(const char *key, const void *value, size_t len);
int settings_get(const char *key, void *value, size_t max_len);
int settings_delete(const char *key);
int settings_foreach(settings_iter_cb cb, void *arg);

#ifdef __cplusplus
}
#endif

#endif
