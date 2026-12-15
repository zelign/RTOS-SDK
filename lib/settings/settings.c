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
	struct fdb_blob blob;
	return fdb_kv_set_blob(&kvdb, key,
			       fdb_blob_make(&blob, value, len)) == FDB_NO_ERR ? 0 : -1;
}

int settings_get(const char *key, void *value, size_t max_len)
{
	if (!ready || !key || !value)
		return -1;
	struct fdb_kv kv;
	if (!fdb_kv_get_obj(&kvdb, key, &kv))
		return -1;
	struct fdb_blob blob;
	return (int)fdb_kv_get_blob(&kvdb, key,
				    fdb_blob_make(&blob, value, max_len));
}

int settings_delete(const char *key)
{
	if (!ready || !key)
		return -1;
	return fdb_kv_del(&kvdb, key) == FDB_NO_ERR ? 0 : -1;
}

int settings_foreach(settings_iter_cb cb, void *arg)
{
	if (!ready || !cb)
		return -1;
	struct fdb_kv_iterator itr = { 0 };
	uint8_t value[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	fdb_kv_iterator_init(&kvdb, &itr);
	while (fdb_kv_iterate(&kvdb, &itr)) {
		struct fdb_blob blob;
		size_t len = fdb_kv_get_blob(&kvdb, itr.curr_kv.name,
					     fdb_blob_make(&blob, value, sizeof(value)));
		if (cb(itr.curr_kv.name, value, len, arg))
			return 1;
	}
	return 0;
}

#else

struct ram_kv {
	char key[CONFIG_SETTINGS_KEY_SIZE];
	uint8_t value[CONFIG_SETTINGS_MAX_VALUE_SIZE];
	size_t len;
	int used;
};

static struct ram_kv items[8];

int settings_init(void) { return 0; }

int settings_set(const char *key, const void *value, size_t len)
{
	if (!key || !value || len >= CONFIG_SETTINGS_MAX_VALUE_SIZE)
		return -1;
	for (size_t i = 0; i < 8; i++) {
		if (!items[i].used || strcmp(items[i].key, key) == 0) {
			strncpy(items[i].key, key, sizeof(items[i].key) - 1);
			items[i].key[sizeof(items[i].key) - 1] = '\0';
			memcpy(items[i].value, value, len);
			items[i].len = len;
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
			size_t len = items[i].len;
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

int settings_foreach(settings_iter_cb cb, void *arg)
{
	if (!cb)
		return -1;
	for (size_t i = 0; i < 8; i++) {
		if (items[i].used &&
		    cb(items[i].key, items[i].value, items[i].len, arg))
			return 1;
	}
	return 0;
}

#endif
