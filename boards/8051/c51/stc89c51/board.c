/*
 * STC89C52 board support.  SDCC provides the 8052 SFR/SBIT declarations.
 * SPDX-License-Identifier: MIT
 */
#include <8052.h>
#include "board.h"
#include "board_cfg.h"

void board_init(void)
{
	/* P2.0 drives an active-low LED on the common STC89C52 carrier. */
	P2_0 = 1;
}

void board_led_set(int on)
{
#if BOARD_LED_ACTIVE_LOW
	P2_0 = on ? 0 : 1;
#else
	P2_0 = on ? 1 : 0;
#endif
}

void board_delay_ms(unsigned int ms)
{
	while (ms--) {
		for (volatile unsigned int i = 0; i < 110; i++)
			;
	}
}
