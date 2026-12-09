/*
 * RAM-backed FAL flash device used by the settings/FlashDB validation build.
 * SPDX-License-Identifier: MIT
 */

#include "fal_def.h"
#include <string.h>

#define SDK_FAL_SIZE (32U * 1024U)
#define SDK_FAL_BLOCK 4096U

static uint8_t ram_flash[SDK_FAL_SIZE];
static int ram_flash_ready;

static int ram_flash_init(void)
{
	if (!ram_flash_ready) {
		memset(ram_flash, 0xFF, sizeof(ram_flash));
		ram_flash_ready = 1;
	}
	return 0;
}

static int ram_flash_read(long offset, uint8_t *buf, size_t size)
{
	if (offset < 0 || (size_t)offset + size > SDK_FAL_SIZE)
		return -1;
	memcpy(buf, ram_flash + offset, size);
	return (int)size;
}

static int ram_flash_write(long offset, const uint8_t *buf, size_t size)
{
	if (offset < 0 || (size_t)offset + size > SDK_FAL_SIZE)
		return -1;
	/* NOR-like: programming can only clear bits. */
	for (size_t i = 0; i < size; i++)
		ram_flash[offset + i] &= buf[i];
	return (int)size;
}

static int ram_flash_erase(long offset, size_t size)
{
	if (offset < 0 || (size_t)offset + size > SDK_FAL_SIZE)
		return -1;
	memset(ram_flash + offset, 0xFF, size);
	return (int)size;
}

struct fal_flash_dev sdk_ram_flash = {
	.name = "sdkram",
	.addr = 0,
	.len = SDK_FAL_SIZE,
	.blk_size = SDK_FAL_BLOCK,
	.ops = {
		.init = ram_flash_init,
		.read = ram_flash_read,
		.write = ram_flash_write,
		.erase = ram_flash_erase,
	},
	.write_gran = 1,
};
