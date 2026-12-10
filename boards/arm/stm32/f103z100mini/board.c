/*
 * Z100 Mini board init.
 * SPDX-License-Identifier: MIT
 */
#include "board_init.h"
#include "initcall.h"
#include "soc.h"

#include "clock.h"
uint32_t SystemCoreClock = BOARD_SYSCLK_HZ;

static void board_clock_init(void)
{
	clock_stm32_init();
}

BOOT_INIT_1(board_clock_init);

void board_init(void)
{
}
