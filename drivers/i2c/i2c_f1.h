/*
 * Bit-banged I2C1 helpers for the Z100 Mini (PB6 SCL / PB7 SDA).
 * SPDX-License-Identifier: MIT
 */
#ifndef __I2C_F1_H__
#define __I2C_F1_H__

#include <stdint.h>
#include <stddef.h>

int i2c1_init(void);
int i2c1_write(uint8_t addr, const uint8_t *buf, size_t len);
int i2c1_read(uint8_t addr, uint8_t *buf, size_t len);

#endif
