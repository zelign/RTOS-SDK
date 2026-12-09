/*
 * Copyright (c) 2023-2024 Simon. All rights reserved.
 * SPDX-License-Identifier: MIT
 */

#ifndef __BOARD_INIT_H__
#define __BOARD_INIT_H__

#include "board_cfg.h"
#include "nvic.h"

void board_init(void);

/* STM32F1 clock tree: 8 MHz HSE -> 72 MHz SYSCLK */
void clock_init_f1(void);

#endif
