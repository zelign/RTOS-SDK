/*
 * FatFs adapter over the SDK block layer.
 * SPDX-License-Identifier: MIT
 */

#include "fs.h"
#include "ff.h"
#include "diskio.h"
#include <string.h>
#include <stdio.h>

DWORD get_fattime(void)
{
	return ((DWORD)(2026 - 1980) << 25) | ((DWORD)1 << 21) |
	       ((DWORD)1 << 16);
}

static FATFS fatfs;
static FIL fil;
static DWORD work[FF_MAX_SS / sizeof(DWORD)];

DSTATUS disk_status(BYTE pdrv)
{
	return pdrv == 0 ? 0 : STA_NOINIT;
}

DSTATUS disk_initialize(BYTE pdrv)
{
	return pdrv == 0 ? 0 : STA_NOINIT;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv != 0 || !count)
		return RES_PARERR;
	return fs_block_read((uint32_t)sector, buff, count) == 0 ? RES_OK :
								   RES_ERROR;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv != 0 || !count)
		return RES_PARERR;
	return fs_block_write((uint32_t)sector, buff, count) == 0 ? RES_OK :
								    RES_ERROR;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
	if (pdrv != 0)
		return RES_PARERR;
	switch (cmd) {
	case CTRL_SYNC:
		return RES_OK;
	case GET_SECTOR_COUNT:
		*(LBA_t *)buff = fs_block_count();
		return RES_OK;
	case GET_SECTOR_SIZE:
		*(WORD *)buff = FS_BLOCK_SIZE;
		return RES_OK;
	case GET_BLOCK_SIZE:
		*(DWORD *)buff = 1;
		return RES_OK;
	default:
		return RES_PARERR;
	}
}

int fs_mount_default(void)
{
	if (fs_block_count() == 0U)
		return -1;
	FRESULT res = f_mount(&fatfs, "", 1);
	if (res == FR_NO_FILESYSTEM) {
		res = f_mkfs("", NULL, work, sizeof(work));
		if (res != FR_OK)
			return -1;
		res = f_mount(&fatfs, "", 1);
	}
	return res == FR_OK ? 0 : -1;
}

int fs_selftest(void)
{
	static const char payload[] = "rtos-sdk fatfs selftest";
	char readback[sizeof(payload)] = { 0 };
	UINT written = 0;
	UINT read = 0;

	FRESULT res = f_open(&fil, "selftest.txt", FA_CREATE_ALWAYS | FA_WRITE);
	if (res != FR_OK)
		return -1;
	res = f_write(&fil, payload, sizeof(payload), &written);
	f_close(&fil);
	if (res != FR_OK || written != sizeof(payload))
		return -1;

	res = f_open(&fil, "selftest.txt", FA_READ);
	if (res != FR_OK)
		return -1;
	res = f_read(&fil, readback, sizeof(readback), &read);
	f_close(&fil);
	if (res != FR_OK || read != sizeof(payload) ||
	    memcmp(payload, readback, sizeof(payload)) != 0)
		return -1;
	f_unlink("selftest.txt");
	printf("[fs] fatfs selftest ok\n");
	return 0;
}
