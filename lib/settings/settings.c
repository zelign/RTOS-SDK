/*
 * Settings implementation backed by FlashDB KVDB (or a small RAM fallback).
 * SPDX-License-Identifier: MIT
 */

#include "settings.h"
#include "autoconfig.h"
#include <string.h>
#include <stdio.h>

#if defined(CONFIG_SETTINGS_BACKEND_FLASHDB)
#include "flashdb.h"
#include "fal.h"

static struct fdb_kvdb kvdb;
static int ready;

int settings_init(void)
{
	if (ready)
		return 0;
	fal_init();
	if (fdb_kvdb_init(&kvdb, "settings", CONFIG_FLASHDB_PARTITION,
			  NULL, NULL) != FDB_NO_ERR)
		return -1;
	ready = 1;
	return 0;
}

int settings_set(const char *key, const void *value, size_t len)
{
	if (!ready || !key || !value || len >= CONFIG_SETTINGS_MAX_VALUE_SIZE)
		return -1;
	char buf[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	memcpy(buf, value, len);
	buf[len] = '\0';
	return fdb_kv_set(&kvdb, key, buf) == FDB_NO_ERR ? 0 : -1;
}

int settings_get(const char *key, void *value, size_t max_len)
{
	if (!ready || !key || !value)
		return -1;
	char *v = fdb_kv_get(&kvdb, key);
	if (!v)
		return -1;
	size_t len = strlen(v);
	if (len > max_len)
		len = max_len;
	memcpy(value, v, len);
	return (int)len;
}

int settings_delete(const char *key)
{
	if (!ready || !key)
		return -1;
	return fdb_kv_del(&kvdb, key) == FDB_NO_ERR ? 0 : -1;
}

#else

struct ram_kv {
	char key[CONFIG_SETTINGS_KEY_SIZE];
	char value[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	int used;
};

static struct ram_kv items[8];

int settings_init(void) { return 0; }

int settings_set(const char *key, const void *value, size_t len)
{
	for (size_t i = 0; i < 8; i++) {
		if (!items[i].used || strcmp(items[i].key, key) == 0) {
			strncpy(items[i].key, key, sizeof(items[i].key) - 1);
			if (len >= sizeof(items[i].value))
				len = sizeof(items[i].value) - 1;
			memcpy(items[i].value, value, len);
			items[i].value[len] = '\0';
			items[i].used = 1;
			return 0;
		}
	}
	return -1;
}

int settings_get(const char *key, void *value, size_t max_len)
{
	for (size_t i = 0; i < 8; i++) {
		if (items[i].used && strcmp(items[i].key, key) == 0) {
			size_t len = strlen(items[i].value);
			if (len > max_len)
				len = max_len;
			memcpy(value, items[i].value, len);
			return (int)len;
		}
	}
	return -1;
}

int settings_delete(const char *key)
{
	for (size_t i = 0; i < 8; i++) {
		if (items[i].used && strcmp(items[i].key, key) == 0) {
			items[i].used = 0;
			return 0;
		}
	}
	return -1;
}

#endif
