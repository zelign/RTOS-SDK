/*
 * Logical 512-byte block layer for the selected FS media.
 * SPDX-License-Identifier: MIT
 */

#include "fs.h"
#include "autoconfig.h"
#include "device.h"
#include "driver_api.h"
#include <string.h>

#if defined(CONFIG_FS_MEDIA_RAM)
static uint8_t ramdisk[CONFIG_FS_RAM_DISK_SIZE];
#endif

static const struct block_api *external_block(void)
{
	const char *name = NULL;
#if defined(CONFIG_FS_MEDIA_SPI_FLASH)
	name = "z100mini-flash";
#elif defined(CONFIG_FS_MEDIA_SD)
	name = "z100mini-sd0";
#endif
	if (!name)
		return NULL;
	const struct device *dev = device_get_binding(name);
	if (!dev || !dev->api)
		return NULL;
	return (const struct block_api *)dev->api;
}

uint32_t fs_block_count(void)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	return CONFIG_FS_RAM_DISK_SIZE / FS_BLOCK_SIZE;
#else
	const struct block_api *blk = external_block();
	if (!blk)
		return 0;
	uint64_t total = (uint64_t)blk->block_size * blk->block_count;
	return (uint32_t)(total / FS_BLOCK_SIZE);
#endif
}

int fs_block_read(uint32_t block, void *buf, uint32_t count)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	if ((block + count) * FS_BLOCK_SIZE > CONFIG_FS_RAM_DISK_SIZE)
		return -1;
	memcpy(buf, &ramdisk[block * FS_BLOCK_SIZE], count * FS_BLOCK_SIZE);
	return 0;
#else
	const struct block_api *blk = external_block();
	if (!blk)
		return -1;
	if (blk->block_size == FS_BLOCK_SIZE)
		return blk->read(block, buf, count);
	if (blk->block_size == 4096) {
		uint8_t tmp[4096];
		uint32_t done = 0;
		while (done < count) {
			uint32_t logical = block + done;
			uint32_t phys = logical / 8U;
			uint32_t off = (logical % 8U) * FS_BLOCK_SIZE;
			if (blk->read(phys, tmp, 1) != 0)
				return -1;
			uint32_t n = count - done;
			if (n > 8U)
				n = 8U;
			memcpy((uint8_t *)buf + done * FS_BLOCK_SIZE, tmp + off,
			       n * FS_BLOCK_SIZE);
			done += n;
		}
		return 0;
	}
	return -1;
#endif
}

int fs_block_write(uint32_t block, const void *buf, uint32_t count)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	if ((block + count) * FS_BLOCK_SIZE > CONFIG_FS_RAM_DISK_SIZE)
		return -1;
	memcpy(&ramdisk[block * FS_BLOCK_SIZE], buf, count * FS_BLOCK_SIZE);
	return 0;
#else
	const struct block_api *blk = external_block();
	if (!blk)
		return -1;
	if (blk->block_size == FS_BLOCK_SIZE)
		return blk->write(block, buf, count);
	if (blk->block_size == 4096) {
		uint8_t tmp[4096];
		uint32_t done = 0;
		while (done < count) {
			uint32_t logical = block + done;
			uint32_t phys = logical / 8U;
			uint32_t off = (logical % 8U) * FS_BLOCK_SIZE;
			if (blk->read(phys, tmp, 1) != 0)
				return -1;
			uint32_t n = count - done;
			if (n > 8U)
				n = 8U;
			memcpy(tmp + off, (const uint8_t *)buf + done * FS_BLOCK_SIZE,
			       n * FS_BLOCK_SIZE);
			if (blk->write(phys, tmp, 1) != 0)
				return -1;
			done += n;
		}
		return 0;
	}
	return -1;
#endif
}
