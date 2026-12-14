/*
 * Common file-system facade used by the SDK validation matrix.
 * SPDX-License-Identifier: MIT
 */
#ifndef __FS_H__
#define __FS_H__

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FS_BLOCK_SIZE 512U

int fs_mount_default(void);
int fs_selftest(void);
int fs_block_read(uint32_t block, void *buf, uint32_t count);
int fs_block_write(uint32_t block, const void *buf, uint32_t count);
uint32_t fs_block_count(void);

#ifdef __cplusplus
}
#endif

#endif
