/*
 * Logical 512-byte block layer for the selected FS media.
 * SPDX-License-Identifier: MIT
 */

#include "fs.h"
#include "autoconfig.h"
#include "device.h"
#include "driver_api.h"
#include <string.h>

#define FS_MAX_PHYSICAL_BLOCK_SIZE 4096U

#if defined(CONFIG_FS_MEDIA_RAM)
static uint8_t ramdisk[CONFIG_FS_RAM_DISK_SIZE];

static int ram_range(uint32_t block, uint32_t count)
{
	const uint32_t block_count = CONFIG_FS_RAM_DISK_SIZE / FS_BLOCK_SIZE;
	return block <= block_count && count <= block_count - block;
}
#else
static const struct device *external_block_device(void)
{
	const char *name = NULL;

#if defined(CONFIG_FS_MEDIA_SPI_FLASH)
	name = "flash0";
#elif defined(CONFIG_FS_MEDIA_SD)
	name = "sd0";
#endif
	if (!name)
		return NULL;

	const struct device *dev = device_get_binding(name);
	if (!device_is_ready(dev) || !dev->api)
		return NULL;
	const struct block_api *api = (const struct block_api *)dev->api;
	if (!api->get_geometry || !api->read || !api->write)
		return NULL;
	return dev;
}

static int external_layout(const struct device *dev, uint32_t *block_size,
			   uint32_t *logical_count, uint64_t *offset)
{
	const struct block_api *api;
	uint32_t physical_size, physical_count;
	uint64_t total_size, partition_offset, partition_size;

	if (!dev || !dev->api || !block_size || !logical_count || !offset)
		return -1;
	api = (const struct block_api *)dev->api;
	if (!api->get_geometry ||
	    api->get_geometry(dev, &physical_size, &physical_count) != 0 ||
	    physical_size < FS_BLOCK_SIZE ||
	    physical_size > FS_MAX_PHYSICAL_BLOCK_SIZE ||
	    physical_size % FS_BLOCK_SIZE != 0U || !physical_count)
		return -1;
	total_size = (uint64_t)physical_size * physical_count;

#if defined(CONFIG_FS_PARTITION_OFFSET) && defined(CONFIG_FS_PARTITION_SIZE)
	partition_offset = CONFIG_FS_PARTITION_OFFSET;
	partition_size = CONFIG_FS_PARTITION_SIZE;
#else
	partition_offset = 0U;
	partition_size = total_size;
#endif
	if (partition_offset % FS_BLOCK_SIZE ||
	    partition_size % FS_BLOCK_SIZE ||
	    partition_offset > total_size ||
	    partition_size > total_size - partition_offset)
		return -1;
	*block_size = physical_size;
	*logical_count = (uint32_t)(partition_size / FS_BLOCK_SIZE);
	*offset = partition_offset;
	return *logical_count ? 0 : -1;
}

static int external_transfer(uint32_t block, void *buf, uint32_t count,
			     int write)
{
	const struct device *dev = external_block_device();
	const struct block_api *api;
	uint32_t physical_size, logical_count;
	uint64_t partition_offset;
	uint64_t byte_offset;
	uint8_t scratch[FS_MAX_PHYSICAL_BLOCK_SIZE];
	uint8_t *bytes = (uint8_t *)buf;

	if ((count && !buf) ||
	    external_layout(dev, &physical_size, &logical_count,
			    &partition_offset) != 0 ||
	    block > logical_count || count > logical_count - block)
		return -1;
	if (!count)
		return 0;
	api = (const struct block_api *)dev->api;
	byte_offset = partition_offset + (uint64_t)block * FS_BLOCK_SIZE;
	for (uint32_t done = 0; done < count;) {
		uint32_t physical_block = (uint32_t)(byte_offset / physical_size);
		uint32_t within_block = (uint32_t)(byte_offset % physical_size);
		uint32_t chunk = physical_size - within_block;
		if (chunk > (count - done) * FS_BLOCK_SIZE)
			chunk = (count - done) * FS_BLOCK_SIZE;

		if (physical_size == FS_BLOCK_SIZE) {
			int ret = write ? api->write(dev, physical_block,
						     bytes + done * FS_BLOCK_SIZE, 1U) :
					  api->read(dev, physical_block,
						    bytes + done * FS_BLOCK_SIZE, 1U);
			if (ret != 0)
				return ret;
			done++;
			byte_offset += FS_BLOCK_SIZE;
			continue;
		}

		if (api->read(dev, physical_block, scratch, 1U) != 0)
			return -1;
		if (write) {
			memcpy(scratch + within_block, bytes + done * FS_BLOCK_SIZE,
			       chunk);
			if (api->write(dev, physical_block, scratch, 1U) != 0)
				return -1;
		} else {
			memcpy(bytes + done * FS_BLOCK_SIZE,
			       scratch + within_block, chunk);
		}
		done += chunk / FS_BLOCK_SIZE;
		byte_offset += chunk;
	}
	return 0;
}
#endif

uint32_t fs_block_count(void)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	return CONFIG_FS_RAM_DISK_SIZE / FS_BLOCK_SIZE;
#else
	const struct device *dev = external_block_device();
	uint32_t block_size, logical_count;
	uint64_t offset;
	return external_layout(dev, &block_size, &logical_count, &offset) == 0 ?
		logical_count : 0U;
#endif
}

int fs_block_read(uint32_t block, void *buf, uint32_t count)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	if ((count && !buf) || !ram_range(block, count))
		return -1;
	if (count)
		memcpy(buf, &ramdisk[(size_t)block * FS_BLOCK_SIZE],
		       (size_t)count * FS_BLOCK_SIZE);
	return 0;
#else
	return external_transfer(block, buf, count, 0);
#endif
}

int fs_block_write(uint32_t block, const void *buf, uint32_t count)
{
#if defined(CONFIG_FS_MEDIA_RAM)
	if ((count && !buf) || !ram_range(block, count))
		return -1;
	if (count)
		memcpy(&ramdisk[(size_t)block * FS_BLOCK_SIZE], buf,
		       (size_t)count * FS_BLOCK_SIZE);
	return 0;
#else
	return external_transfer(block, (void *)buf, count, 1);
#endif
}
