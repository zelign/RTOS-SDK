/*
 * Map the FreeRTOS SDCC/Cygnal 8051 port SFR names onto the STC89C5x
 * Timer 2 registers.  This is a project-side adapter; the upstream port is
 * not modified.
 */
#ifndef __FREERTOS_CYGNAL_COMPAT_H__
#define __FREERTOS_CYGNAL_COMPAT_H__

#include <8052.h>

extern volatile unsigned char sfr_page;

#define SFRPAGE sfr_page
#define TMR2CN T2CON
#define TMR2CF T2CON
#define TMR2L TL2
#define TMR2H TH2

#endif
