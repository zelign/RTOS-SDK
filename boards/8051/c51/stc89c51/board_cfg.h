/*
 * Generic STC89C51 (8051) board data.
 *
 * The STC89C51 is pin-compatible with the common STC89C52 carrier used by the
 * SDK: LED P2.0 (active low), key P3.2, UART P3.1/P3.0, 11.0592 MHz crystal.
 * The part-specific difference is the 4 KiB code / 128 B RAM configuration.
 */
#ifndef __BOARD_CFG_H__
#define __BOARD_CFG_H__

#define BOARD_NAME_STR "stc89c51"
#define BOARD_SOC_STR "stc89c51"
#define BOARD_XTAL_HZ 11059200UL
#define BOARD_CODE_SIZE 4096
#define BOARD_XRAM_SIZE 0

#define BOARD_LED_PORT 2
#define BOARD_LED_BIT 0
#define BOARD_LED_ACTIVE_LOW 1

#define BOARD_KEY_PORT 3
#define BOARD_KEY_BIT 2

#define BOARD_UART_TX_BIT 1
#define BOARD_UART_RX_BIT 0

#endif
