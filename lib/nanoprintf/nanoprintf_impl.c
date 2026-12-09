/*
 * Project-side nanoprintf instantiation.  The upstream directory is a
 * header-only library; this file is the single implementation TU when
 * CONFIG_NANO_PRINTF is enabled.
 * SPDX-License-Identifier: MIT
 */

#define NANOPRINTF_IMPLEMENTATION
#include "nanoprintf.h"

extern void putc_usart1(char c);

void _npf_putc(int c, void *priv)
{
	(void)priv;
	putc_usart1((char)c);
}
