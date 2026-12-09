/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 */

#ifndef __SDK_MALLOC_H__
#define __SDK_MALLOC_H__

#include <stddef.h>

void *sdk_malloc(size_t size);
void sdk_free(void *ptr);
void *sdk_calloc(size_t nmemb, size_t size);
void *sdk_realloc(void *ptr, size_t size);
size_t sdk_heap_free(void);

#endif
