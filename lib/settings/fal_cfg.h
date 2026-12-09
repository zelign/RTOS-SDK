/*
 * FAL flash and partition table for the SDK settings store.
 * SPDX-License-Identifier: MIT
 */
#ifndef _FAL_CFG_H_
#define _FAL_CFG_H_

#include "fal_def.h"
#include "autoconfig.h"

#define FAL_PART_HAS_TABLE_CFG

extern struct fal_flash_dev sdk_ram_flash;

#define FAL_FLASH_DEV_TABLE \
{ \
	&sdk_ram_flash, \
}

#define FAL_PART_TABLE \
{ \
	{ FAL_PART_MAGIC_WORD, "settings", "sdkram", 0, 32 * 1024, 0 }, \
}

#endif
