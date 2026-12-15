/*
 * Copyright (c) 2021-2026 Simon, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */
#include "system.h"
#include "stdarg.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
        FMT_LEFT  = 1U << 0,
        FMT_PLUS  = 1U << 1,
        FMT_SPACE = 1U << 2,
        FMT_ALT   = 1U << 3,
        FMT_ZERO  = 1U << 4,
};

enum fmt_length {
        LEN_DEFAULT,
        LEN_HH,
        LEN_H,
        LEN_L,
        LEN_LL,
        LEN_Z,
        LEN_T,
        LEN_J,
};

static void emit_char(char c, int *count)
{
        putc_usart1(c);
        ++*count;
}

static void emit_repeat(char c, int n, int *count)
{
        while (n-- > 0)
                emit_char(c, count);
}

static int digit_value(char c)
{
        if (c >= '0' && c <= '9')
                return c - '0';
        if (c >= 'a' && c <= 'z')
                return c - 'a' + 10;
        if (c >= 'A' && c <= 'Z')
                return c - 'A' + 10;
        return -1;
}

static int emit_string(const char *s, int width, int precision,
                       unsigned flags, int *count)
{
        int len = 0;

        if (!s)
                s = "(null)";
        while (s[len] && (precision < 0 || len < precision))
                ++len;

        int padding = width > len ? width - len : 0;
        if (!(flags & FMT_LEFT))
                emit_repeat(' ', padding, count);
        for (int i = 0; i < len; ++i)
                emit_char(s[i], count);
        if (flags & FMT_LEFT)
                emit_repeat(' ', padding, count);
        return 0;
}

static int emit_number(unsigned long long value, int negative, unsigned base,
                       int uppercase, int width, int precision,
                       unsigned flags, const char *prefix, int *count)
{
        char digits[sizeof(value) * 8U + 1U];
        const char *alphabet = uppercase ?
                "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ" :
                "0123456789abcdefghijklmnopqrstuvwxyz";
        int n = 0;

        if (value == 0) {
                if (precision != 0)
                        digits[n++] = '0';
        } else {
                while (value) {
                        digits[n++] = alphabet[value % base];
                        value /= base;
                }
        }

        char sign = negative ? '-' :
                    (flags & FMT_PLUS) ? '+' :
                    (flags & FMT_SPACE) ? ' ' : '\0';
        int prefix_len = prefix ? (int)strlen(prefix) : 0;
        int precision_zeros = precision > n ? precision - n : 0;
        int total = n + precision_zeros + prefix_len + (sign ? 1 : 0);
        int padding = width > total ? width - total : 0;
        int width_zeros = 0;

        if ((flags & FMT_ZERO) && !(flags & FMT_LEFT) && precision < 0) {
                width_zeros = padding;
                padding = 0;
        }
        if (!(flags & FMT_LEFT))
                emit_repeat(' ', padding, count);
        if (sign)
                emit_char(sign, count);
        if (prefix)
                while (*prefix)
                        emit_char(*prefix++, count);
        emit_repeat('0', width_zeros + precision_zeros, count);
        while (n--)
                emit_char(digits[n], count);
        if (flags & FMT_LEFT)
                emit_repeat(' ', padding, count);
        return 0;
}

static long long get_signed(va_list *args, enum fmt_length length)
{
        switch (length) {
        case LEN_HH:
                return (signed char)va_arg(*args, int);
        case LEN_H:
                return (short)va_arg(*args, int);
        case LEN_L:
                return va_arg(*args, long);
        case LEN_LL:
        case LEN_J:
                return va_arg(*args, long long);
        case LEN_Z:
        case LEN_T:
                return va_arg(*args, ptrdiff_t);
        default:
                return va_arg(*args, int);
        }
}

static unsigned long long get_unsigned(va_list *args, enum fmt_length length)
{
        switch (length) {
        case LEN_HH:
                return (unsigned char)va_arg(*args, unsigned int);
        case LEN_H:
                return (unsigned short)va_arg(*args, unsigned int);
        case LEN_L:
                return va_arg(*args, unsigned long);
        case LEN_LL:
        case LEN_J:
                return va_arg(*args, unsigned long long);
        case LEN_Z:
                return va_arg(*args, size_t);
        case LEN_T:
                return va_arg(*args, uintptr_t);
        default:
                return va_arg(*args, unsigned int);
        }
}

int printf(const char *fmt, ...)
{
        va_list args;
        int count = 0;

        if (!fmt)
                return -1;
        va_start(args, fmt);

        while (*fmt) {
                if (*fmt != '%') {
                        char c = *fmt++;
                        if (c == '\n')
                                emit_char('\r', &count);
                        emit_char(c, &count);
                        continue;
                }
                ++fmt;

                if (*fmt == '%') {
                        emit_char('%', &count);
                        ++fmt;
                        continue;
                }

                unsigned flags = 0;
                int parsing = 1;
                while (parsing) {
                        switch (*fmt) {
                        case '-': flags |= FMT_LEFT; ++fmt; break;
                        case '+': flags |= FMT_PLUS; ++fmt; break;
                        case ' ': flags |= FMT_SPACE; ++fmt; break;
                        case '#': flags |= FMT_ALT; ++fmt; break;
                        case '0': flags |= FMT_ZERO; ++fmt; break;
                        default: parsing = 0; break;
                        }
                }

                int width = 0;
                if (*fmt == '*') {
                        width = va_arg(args, int);
                        ++fmt;
                        if (width < 0) {
                                flags |= FMT_LEFT;
                                width = -width;
                        }
                } else {
                        while (*fmt >= '0' && *fmt <= '9') {
                                width = width * 10 + (*fmt++ - '0');
                        }
                }

                int precision = -1;
                if (*fmt == '.') {
                        ++fmt;
                        precision = 0;
                        if (*fmt == '*') {
                                precision = va_arg(args, int);
                                ++fmt;
                                if (precision < 0)
                                        precision = -1;
                        } else {
                                while (*fmt >= '0' && *fmt <= '9')
                                        precision = precision * 10 +
                                                    (*fmt++ - '0');
                        }
                }

                enum fmt_length length = LEN_DEFAULT;
                if (*fmt == 'h') {
                        ++fmt;
                        length = LEN_H;
                        if (*fmt == 'h') {
                                ++fmt;
                                length = LEN_HH;
                        }
                } else if (*fmt == 'l') {
                        ++fmt;
                        length = LEN_L;
                        if (*fmt == 'l') {
                                ++fmt;
                                length = LEN_LL;
                        }
                } else if (*fmt == 'z') {
                        ++fmt;
                        length = LEN_Z;
                } else if (*fmt == 't') {
                        ++fmt;
                        length = LEN_T;
                } else if (*fmt == 'j') {
                        ++fmt;
                        length = LEN_J;
                }

                char spec = *fmt;
                if (!spec)
                        break;
                ++fmt;

                switch (spec) {
                case 'c': {
                        char c = (char)va_arg(args, int);
                        int padding = width > 1 ? width - 1 : 0;
                        if (!(flags & FMT_LEFT))
                                emit_repeat(' ', padding, &count);
                        emit_char(c, &count);
                        if (flags & FMT_LEFT)
                                emit_repeat(' ', padding, &count);
                        break;
                }
                case 's':
                        emit_string(va_arg(args, const char *), width,
                                    precision, flags, &count);
                        break;
                case 'd':
                case 'i': {
                        long long signed_value = get_signed(&args, length);
                        int negative = signed_value < 0;
                        unsigned long long magnitude = negative ?
                                0ULL - (unsigned long long)signed_value :
                                (unsigned long long)signed_value;
                        emit_number(magnitude, negative, 10U, 0, width,
                                    precision, flags, NULL, &count);
                        break;
                }
                case 'u':
                case 'o':
                case 'x':
                case 'X': {
                        unsigned base = spec == 'o' ? 8U :
                                        (spec == 'u' ? 10U : 16U);
                        unsigned long long value = get_unsigned(&args, length);
                        const char *prefix = NULL;
                        if ((flags & FMT_ALT) && value && base == 16U)
                                prefix = spec == 'X' ? "0X" : "0x";
                        else if ((flags & FMT_ALT) && value && base == 8U)
                                prefix = "0";
                        emit_number(value, 0, base, spec == 'X', width,
                                    precision, flags, prefix, &count);
                        break;
                }
                case 'p': {
                        uintptr_t value = (uintptr_t)va_arg(args, void *);
                        emit_number(value, 0, 16U, 0, width, precision,
                                    flags, "0x", &count);
                        break;
                }
                default:
                        emit_char('%', &count);
                        emit_char(spec, &count);
                        break;
                }
        }

        va_end(args);
        return count;
}

