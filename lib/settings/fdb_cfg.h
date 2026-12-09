/*
 * FlashDB configuration for the SDK.
 * SPDX-License-Identifier: MIT
 */
#ifndef _FDB_CFG_H_
#define _FDB_CFG_H_

#include "autoconfig.h"

#define FDB_USING_KVDB
#define FDB_USING_FAL_MODE
#define FDB_WRITE_GRAN 1
#define FDB_USING_READ_CACHE 0

#ifdef CONFIG_FLASHDB_TSDB
#define FDB_USING_TSDB
#endif

#endif
