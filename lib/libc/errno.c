/*
 * Minimal newlib errno backend for the freestanding SDK libc.
 * SPDX-License-Identifier: MIT
 */
int *__errno(void)
{
	static int errno_value;
	return &errno_value;
}
