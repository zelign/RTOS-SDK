/*
 * Serial ISR placeholder for the Cygnal 8051 port.  The upstream portmacro
 * declares the UART vector; applications may override this weak-like stub.
 */
#include "FreeRTOS.h"
void vSerialISR(void) __interrupt(4)
{
}

volatile unsigned char sfr_page;
