/*
 * Minimal 8051 product: blink the board LED.
 * SPDX-License-Identifier: MIT
 */
#include "board.h"

int main(void)
{
	board_init();
	for (;;) {
		board_led_set(1);
		board_delay_ms(500);
		board_led_set(0);
		board_delay_ms(500);
	}
}
