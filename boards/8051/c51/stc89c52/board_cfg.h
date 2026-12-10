/*
 * Generic STC89C52 (8051) board data.
 *
 * The common STC89C52 development board exposes an active-low LED on P2.0,
 * a key on P3.2, and the UART on P3.0/P3.1.  Adjust the pin macros for a
 * different 8051 carrier board; the product and startup code do not change.
 */
#ifndef __BOARD_CFG_H__
#define __BOARD_CFG_H__

#define BOARD_NAME_STR "stc89c52"
#define BOARD_SOC_STR "stc89c52"
#define BOARD_XTAL_HZ 11059200UL
#define BOARD_CODE_SIZE 8192
#define BOARD_XRAM_SIZE 0

#define BOARD_LED_PORT 2
#define BOARD_LED_BIT 0
#define BOARD_LED_ACTIVE_LOW 1

#define BOARD_KEY_PORT 3
#define BOARD_KEY_BIT 2

#define BOARD_UART_TX_BIT 1
#define BOARD_UART_RX_BIT 0

#endif
