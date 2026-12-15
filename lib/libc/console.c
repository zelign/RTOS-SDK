/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 *
 * Weak console backend.  A USART/USB driver can override putc_usart1() with a
 * strong definition; builds without a console (kernel test matrix) link these
 * no-op stubs so the C library still resolves.
 */

#include "system.h"

__attribute__((weak)) void putc_usart1(char c)
{
	(void)c;
}

__attribute__((weak)) void puts_usart1(char *s)
{
	(void)s;
}

__attribute__((weak)) char getc_usart1_loop(bool *flag)
{
	if (flag)
		*flag = FALSE;
	return 0;
}

__attribute__((weak)) char *gets_usart1(void)
{
	return NULL;
}

__attribute__((weak)) void put32_usart1(int i)
{
	(void)i;
}
