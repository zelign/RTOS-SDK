/* SPDX-License-Identifier: MIT */
#ifndef SDK_POSIX_TICK_TIME_H
#define SDK_POSIX_TICK_TIME_H

#include "posix.h"

/* Split seconds first. Scaling the whole tick count overflows after 71 min
 * at 1 kHz. The SDK supports rates from 10 through 10000 Hz. */
static int posix_ticks_to_time(struct timespec *tp, uint32_t ticks, uint32_t hz)
{
	if (!hz)
		return -1;
	tp->tv_sec = (time_t)(ticks / hz);
	uint32_t fraction = ticks % hz;
#ifdef __SDCC
	/* SDCC has no 64-bit multiply/divide runtime. Scale in two stages. */
	uint32_t scaled = fraction * 100000UL;
	tp->tv_nsec = (long)((scaled / hz) * 10000UL +
			     ((scaled % hz) * 10000UL) / hz);
#else
	tp->tv_nsec = (long)(((uint64_t)fraction * 1000000000ULL) / hz);
#endif
	return 0;
}

#endif
