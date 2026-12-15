/*
 * littlefs adapter over the SDK block layer.
 * SPDX-License-Identifier: MIT
 */

#include "fs.h"
#include "lfs.h"
#include <string.h>
#include <stdio.h>

static lfs_t lfs;
static lfs_file_t file;
static uint8_t read_buf[FS_BLOCK_SIZE];
static uint8_t prog_buf[FS_BLOCK_SIZE];
static uint8_t lookahead[16];

static int bd_read(const struct lfs_config *c, lfs_block_t block,
		   lfs_off_t off, void *buffer, lfs_size_t size)
{
	(void)c;
	uint8_t tmp[FS_BLOCK_SIZE];
	if (off + size > FS_BLOCK_SIZE)
		return LFS_ERR_IO;
	if (fs_block_read(block, tmp, 1) != 0)
		return LFS_ERR_IO;
	memcpy(buffer, tmp + off, size);
	return 0;
}

static int bd_prog(const struct lfs_config *c, lfs_block_t block,
		   lfs_off_t off, const void *buffer, lfs_size_t size)
{
	(void)c;
	uint8_t tmp[FS_BLOCK_SIZE];
	if (off + size > FS_BLOCK_SIZE)
		return LFS_ERR_IO;
	if (fs_block_read(block, tmp, 1) != 0)
		memset(tmp, 0xFF, sizeof(tmp));
	memcpy(tmp + off, buffer, size);
	return fs_block_write(block, tmp, 1) ? LFS_ERR_IO : 0;
}

static int bd_erase(const struct lfs_config *c, lfs_block_t block)
{
	(void)c;
	uint8_t tmp[FS_BLOCK_SIZE];
	memset(tmp, 0xFF, sizeof(tmp));
	return fs_block_write(block, tmp, 1) ? LFS_ERR_IO : 0;
}

static int bd_sync(const struct lfs_config *c)
{
	(void)c;
	return 0;
}

static struct lfs_config lfs_cfg = {
	.read = bd_read,
	.prog = bd_prog,
	.erase = bd_erase,
	.sync = bd_sync,
	.read_size = 16,
	.prog_size = 16,
	.block_size = FS_BLOCK_SIZE,
	.block_count = 0,
	.cache_size = FS_BLOCK_SIZE,
	.lookahead_size = sizeof(lookahead),
	.read_buffer = read_buf,
	.prog_buffer = prog_buf,
	.lookahead_buffer = lookahead,
};

int fs_mount_default(void)
{
        lfs_cfg.block_count = fs_block_count();
        if (lfs_cfg.block_count == 0U)
                return -1;

        int ret = lfs_mount(&lfs, &lfs_cfg);
        printf("[fs] initial mount=%d blocks=%lu\n", ret,
               (unsigned long)lfs_cfg.block_count);
        if (ret != 0) {
                ret = lfs_format(&lfs, &lfs_cfg);
                printf("[fs] format=%d\n", ret);
                if (ret != 0)
                        return -1;
                ret = lfs_mount(&lfs, &lfs_cfg);
                printf("[fs] remount=%d\n", ret);
                if (ret != 0)
                        return -1;
        }
        return 0;
}

int fs_selftest(void)
{
	static const char payload[] = "rtos-sdk littlefs selftest";
	char readback[sizeof(payload)] = { 0 };
	int ret = lfs_file_open(&lfs, &file,
				"selftest.txt",
				LFS_O_CREAT | LFS_O_RDWR | LFS_O_TRUNC);
	if (ret != 0) {
		printf("[fs] open=%d\n", ret);
		return -1;
	}
	lfs_ssize_t written = lfs_file_write(&lfs, &file, payload,
					     sizeof(payload));
	if (written != (lfs_ssize_t)sizeof(payload)) {
		printf("[fs] write=%ld expected=%u\n", (long)written,
		       (unsigned)sizeof(payload));
		lfs_file_close(&lfs, &file);
		return -1;
	}
	ret = lfs_file_close(&lfs, &file);
	if (ret != 0) {
		printf("[fs] close-write=%d\n", ret);
		return -1;
	}

	ret = lfs_file_open(&lfs, &file, "selftest.txt", LFS_O_RDONLY);
	if (ret != 0) {
		printf("[fs] reopen=%d\n", ret);
		return -1;
	}
	lfs_ssize_t n = lfs_file_read(&lfs, &file, readback, sizeof(readback));
	lfs_file_close(&lfs, &file);
	if (n != (lfs_ssize_t)sizeof(payload)) {
		printf("[fs] read=%ld expected=%u\n", (long)n,
		       (unsigned)sizeof(payload));
		return -1;
	}
	if (memcmp(payload, readback, sizeof(payload)) != 0) {
		printf("[fs] compare FAIL\n");
		return -1;
	}
	ret = lfs_remove(&lfs, "selftest.txt");
	if (ret != 0) {
		printf("[fs] remove=%d\n", ret);
		return -1;
	}
	printf("[fs] littlefs selftest ok\n");
	return 0;
}
