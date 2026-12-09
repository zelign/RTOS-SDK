/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Small first-fit allocator over the linker-defined heap.  This keeps the C
 * library independent of the selected RTOS; kernels that have their own heap
 * (FreeRTOS) continue to use it internally.
 */

#include "sdk_malloc.h"
#include "autoconfig.h"
#include <stdint.h>
#include <string.h>

extern char _heap_start[];
extern char _heap_end[];

typedef struct block {
	size_t size;
	int free;
	struct block *next;
} block_t;

#define ALIGN_UP(x) (((x) + 7U) & ~7U)
#define BLOCK_HDR ALIGN_UP(sizeof(block_t))

static block_t *head;
static int heap_ready;

static void heap_init(void)
{
	uintptr_t start = (uintptr_t)_heap_start;
	uintptr_t end = (uintptr_t)_heap_end;
#ifdef CONFIG_RT_THREAD
	start += CONFIG_RTTHREAD_HEAP_SIZE;
#endif
	start = (start + 7U) & ~(uintptr_t)7U;
	end &= ~(uintptr_t)7U;
	if (end <= start + BLOCK_HDR)
		return;
	head = (block_t *)start;
	head->size = end - start - BLOCK_HDR;
	head->free = 1;
	head->next = NULL;
	heap_ready = 1;
}

static void split(block_t *b, size_t size)
{
	if (b->size < size + BLOCK_HDR + 8U)
		return;
	block_t *n = (block_t *)((uint8_t *)b + BLOCK_HDR + size);
	n->size = b->size - size - BLOCK_HDR;
	n->free = 1;
	n->next = b->next;
	b->size = size;
	b->next = n;
}

void *sdk_malloc(size_t size)
{
	if (!heap_ready)
		heap_init();
	if (!heap_ready || size == 0)
		return NULL;

	size = ALIGN_UP(size);
	for (block_t *b = head; b; b = b->next) {
		if (b->free && b->size >= size) {
			split(b, size);
			b->free = 0;
			return (void *)((uint8_t *)b + BLOCK_HDR);
		}
	}
	return NULL;
}

static void coalesce(void)
{
	for (block_t *b = head; b && b->next; ) {
		if (b->free && b->next->free) {
			b->size += b->next->size + BLOCK_HDR;
			b->next = b->next->next;
		} else {
			b = b->next;
		}
	}
}

void sdk_free(void *ptr)
{
	if (!ptr || !heap_ready)
		return;
	block_t *b = (block_t *)((uint8_t *)ptr - BLOCK_HDR);
	b->free = 1;
	coalesce();
}

void *sdk_calloc(size_t nmemb, size_t size)
{
	size_t total = nmemb * size;
	if (nmemb && total / nmemb != size)
		return NULL;
	void *p = sdk_malloc(total);
	if (p)
		memset(p, 0, total);
	return p;
}

void *sdk_realloc(void *ptr, size_t size)
{
	if (!ptr)
		return sdk_malloc(size);
	if (!size) {
		sdk_free(ptr);
		return NULL;
	}
	block_t *b = (block_t *)((uint8_t *)ptr - BLOCK_HDR);
	if (b->size >= size)
		return ptr;
	void *n = sdk_malloc(size);
	if (!n)
		return NULL;
	memcpy(n, ptr, b->size);
	sdk_free(ptr);
	return n;
}

size_t sdk_heap_free(void)
{
	size_t total = 0;
	for (block_t *b = head; b; b = b->next) {
		if (b->free)
			total += b->size;
	}
	return total;
}
