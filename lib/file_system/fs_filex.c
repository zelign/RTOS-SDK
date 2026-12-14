/*
 * Eclipse FileX adapter over the SDK block layer (standalone build).
 * SPDX-License-Identifier: MIT
 */

#include "fs.h"
#include "fx_api.h"
#include <string.h>
#include <stdio.h>

static FX_MEDIA media;
static FX_FILE file;
static UCHAR cache[FS_BLOCK_SIZE];

static void media_driver(FX_MEDIA *media_ptr)
{
	switch (media_ptr->fx_media_driver_request) {
	case FX_DRIVER_INIT:
		media_ptr->fx_media_driver_status = FX_SUCCESS;
		break;
	case FX_DRIVER_BOOT_READ:
		if (fs_block_read(0, media_ptr->fx_media_memory_buffer, 1) != 0) {
			media_ptr->fx_media_driver_status = FX_IO_ERROR;
			break;
		}
		{
			UCHAR *b = media_ptr->fx_media_memory_buffer;
			if (!((b[0] == 0xEB && b[2] == 0x90) || b[0] == 0xE9)) {
				media_ptr->fx_media_driver_status =
					FX_MEDIA_INVALID;
				break;
			}
		}
		media_ptr->fx_media_driver_status = FX_SUCCESS;
		break;
	case FX_DRIVER_BOOT_WRITE:
		media_ptr->fx_media_driver_status =
			fs_block_write(0, media_ptr->fx_media_driver_buffer, 1) ==
					0 ?
				FX_SUCCESS :
				FX_IO_ERROR;
		break;
	case FX_DRIVER_READ:
		media_ptr->fx_media_driver_status =
			fs_block_read(media_ptr->fx_media_driver_logical_sector,
				      media_ptr->fx_media_driver_buffer,
				      media_ptr->fx_media_driver_sectors) == 0 ?
				FX_SUCCESS :
				FX_IO_ERROR;
		break;
	case FX_DRIVER_WRITE:
		media_ptr->fx_media_driver_status =
			fs_block_write(media_ptr->fx_media_driver_logical_sector,
				       media_ptr->fx_media_driver_buffer,
				       media_ptr->fx_media_driver_sectors) == 0 ?
				FX_SUCCESS :
				FX_IO_ERROR;
		break;
	case FX_DRIVER_FLUSH:
	case FX_DRIVER_ABORT:
	case FX_DRIVER_UNINIT:
		media_ptr->fx_media_driver_status = FX_SUCCESS;
		break;
	default:
		media_ptr->fx_media_driver_status = FX_IO_ERROR;
		break;
	}
}

int fs_mount_default(void)
{
	uint32_t sectors = fs_block_count();
	if (sectors == 0U)
		return -1;
	if (fx_media_open(&media, "RAM", media_driver, NULL, cache,
			  sizeof(cache)) != FX_SUCCESS) {
		if (fx_media_format(&media, media_driver, NULL, cache,
				    sizeof(cache), "RTOS-SDK", 1, 32, 0,
				    sectors, FS_BLOCK_SIZE, 1, 0, 0) !=
		    FX_SUCCESS)
			return -1;
		if (fx_media_open(&media, "RAM", media_driver, NULL, cache,
				  sizeof(cache)) != FX_SUCCESS)
			return -1;
	}
	return 0;
}

int fs_selftest(void)
{
	static const char payload[] = "rtos-sdk filex selftest";
	char readback[sizeof(payload)] = { 0 };
	ULONG actual = 0;

	fx_file_delete(&media, "/selftest.txt");
	if (fx_file_create(&media, "/selftest.txt") != FX_SUCCESS)
		return -1;
	if (fx_file_open(&media, &file, "/selftest.txt", FX_OPEN_FOR_WRITE) !=
	    FX_SUCCESS)
		return -1;
	if (fx_file_write(&file, (VOID *)payload, sizeof(payload)) !=
	    FX_SUCCESS) {
		fx_file_close(&file);
		return -1;
	}
	if (fx_file_seek(&file, 0) != FX_SUCCESS) {
		fx_file_close(&file);
		return -1;
	}
	if (fx_file_read(&file, readback, sizeof(readback), &actual) !=
	    FX_SUCCESS) {
		fx_file_close(&file);
		return -1;
	}
	fx_file_close(&file);
	if (actual != sizeof(payload) ||
	    memcmp(payload, readback, sizeof(payload)) != 0)
		return -1;
	fx_file_delete(&media, "/selftest.txt");
	printf("[fs] filex selftest ok\n");
	return 0;
}
